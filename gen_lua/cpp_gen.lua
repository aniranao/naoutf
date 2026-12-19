local M = {}

local INT_TYPES = {
	{ name = "uint8_t", tmin = 0, tmax = (1 << 8) - 1 },
	{ name = "int8_t", tmin = -(1 << 7), tmax = (1 << 7) - 1 },
	{ name = "uint16_t", tmin = 0, tmax = (1 << 16) - 1 },
	{ name = "int16_t", tmin = -(1 << 15), tmax = (1 << 15) - 1 },
	{ name = "uint32_t", tmin = 0, tmax = (1 << 32) - 1 },
	{ name = "int32_t", tmin = -(1 << 31), tmax = (1 << 31) - 1 },
	{ name = "uint64_t", tmin = 0, tmax = math.maxinteger },
	{ name = "int64_t", tmin = math.mininteger, tmax = math.maxinteger },
}

local function table_bounds(t)
	local lo, hi = nil, nil
	for _, v in pairs(t) do
		if type(v) == "number" then
			if lo == nil or v < lo then
				lo = v
			end
			if hi == nil or v > hi then
				hi = v
			end
		end
	end
	return lo, hi
end

function M.pick_type(t)
	local lo, hi = table_bounds(t)
	if lo == nil or hi == nil then
		error("Cannot pick integer type for empty table")
	end
	for _, spec in ipairs(INT_TYPES) do
		if spec.tmin <= lo and hi <= spec.tmax then
			return spec.name
		end
	end
	error(string.format("no C++ integer type fits range [%d, %d]", lo, hi))
end

local function wrap_items(items, width, initial_indent, subsequent_indent)
	if #items == 0 then
		return initial_indent
	end

	local lines = {}
	local current = initial_indent .. items[1]

	for i = 2, #items do
		local token = ", " .. items[i]
		if #current + #token > width then
			-- Break right after the previous item's trailing comma
			lines[#lines + 1] = current .. ","
			current = subsequent_indent .. items[i]
		else
			current = current .. token
		end
	end

	lines[#lines + 1] = current
	return table.concat(lines, "\n")
end

-- opts: { ctype = string|nil, fmt = function(v)->string, width = number, pad = number }
function M.write_cpp_table(file, name, t, opts)
	opts = opts or {}
	local ctype = opts.ctype or M.pick_type(t)
	local fmt = opts.fmt or tostring
	local width = opts.width or 80
	local pad = opts.pad or 2

	local count = #t + (t[0] ~= nil and 1 or 0)
	local start_idx = (t[0] ~= nil) and 0 or 1
	local end_idx = start_idx + count - 1

	local formatted = {}
	for i = start_idx, end_idx do
		formatted[#formatted + 1] = fmt(t[i])
	end

	local indent = string.rep(" ", pad)
	local body = wrap_items(formatted, width, indent, indent)
	file:write(string.format("static constexpr %s %s[] = {\n%s,\n};\n", ctype, name, body))
end

-- Stolen from libgrapheme gen/util.c
-- Expects `values` to be 0-indexed (0..N-1) with length divisible by 256.
function M.build_major_minor(values)
	local block_size = 1 << 8
	local start_idx = (values[0] ~= nil) and 0 or 1
	local count = (start_idx == 0) and (#values + 1) or #values

	assert(count % block_size == 0, "values length must be a multiple of 256")
	local num_blocks = count // block_size

	local major = {}
	local minor = {} -- 0-indexed array of values
	local minor_len = 0

	for block_idx = 0, num_blocks - 1 do
		local block_start = start_idx + block_idx * block_size

		local matched_offset = -1
		local max_j = minor_len - block_size
		for j = 0, max_j do
			local match = true
			for k = 0, block_size - 1 do
				if minor[j + k] ~= values[block_start + k] then
					match = false
					break
				end
			end
			if match then
				matched_offset = j
				break
			end
		end

		if matched_offset ~= -1 then
			major[#major + 1] = matched_offset
		else
			local new_offset = minor_len
			for k = 0, block_size - 1 do
				minor[minor_len + k] = values[block_start + k]
			end
			minor_len = minor_len + block_size
			major[#major + 1] = new_offset
		end
	end

	return major, minor
end

-- constants: list of { name = "...", value = 123 } or map { kName = 123 }
-- opts: { hex_digits = number|nil, ctype = string|nil }
function M.write_static_constants(file, constants, opts)
	opts = opts or {}
	local hex_digits = opts.hex_digits
	local ctype = opts.ctype

	local entries = {}
	local is_list = (constants[1] ~= nil)
	if is_list then
		for _, item in ipairs(constants) do
			entries[#entries + 1] = { name = item.name, value = item.value }
		end
	else
		local keys = {}
		for k in pairs(constants) do
			keys[#keys + 1] = k
		end
		table.sort(keys)
		for _, k in ipairs(keys) do
			entries[#entries + 1] = { name = k, value = constants[k] }
		end
	end

	for _, entry in ipairs(entries) do
		local t = ctype or M.pick_type({ entry.value })
		local lit
		if hex_digits then
			lit = string.format("0x%0" .. tostring(hex_digits) .. "X", entry.value)
		else
			lit = tostring(entry.value)
		end
		file:write(string.format("static constexpr %s %s = %s;\n", t, entry.name, lit))
	end
end

return M
