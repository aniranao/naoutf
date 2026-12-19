local M = {}

M.MAX_CODEPOINT = 0x10FFFF

function M.trim(s)
	return (s:gsub("^%s+", ""):gsub("%s+$", ""))
end

function M.split(s, sep)
	local out = {}
	local start = 1
	local sep_len = #sep
	while true do
		local pos = s:find(sep, start, true)
		if not pos then
			out[#out + 1] = s:sub(start)
			break
		end
		out[#out + 1] = s:sub(start, pos - 1)
		start = pos + sep_len
	end
	return out
end

local function parse_hex_range(range_str)
	local s = M.trim(range_str)
	local lo_s, hi_s = s:match("^(.-)%.%.(.*)$")
	if lo_s then
		local lo = tonumber(M.trim(lo_s), 16)
		local hi = tonumber(M.trim(hi_s), 16)
		if not lo or not hi then
			error("Invalid hex range: " .. range_str)
		end
		return lo, hi
	end
	local cp = tonumber(s, 16)
	if not cp then
		error("Invalid hex codepoint: " .. range_str)
	end
	return cp, cp
end

function M.ends_with(s, suffix)
	return #suffix == 0 or s:sub(-#suffix) == suffix
end

local function apply_simple_line(table_out, line)
	local semi_pos = line:find(";", 1, true)
	local first_s = semi_pos and line:sub(1, semi_pos - 1) or line
	local rest = semi_pos and line:sub(semi_pos + 1) or ""

	local lo, hi = parse_hex_range(first_s)
	local fields = {}
	if rest ~= "" then
		for _, part in ipairs(M.split(rest, ";")) do
			fields[#fields + 1] = M.trim(part)
		end
	end

	for cp = lo, hi do
		table_out[cp] = fields
	end
end

function M.parse_ucd_simple(path)
	local f = assert(io.open(path, "r"))
	local content = f:read("*a")
	f:close()

	local lines = {}
	for line in (content .. "\n"):gmatch("(.-)\r?\n") do
		lines[#lines + 1] = line
	end

	local table_out = {}
	for cp = 0, M.MAX_CODEPOINT do
		table_out[cp] = {}
	end

	for _, raw in ipairs(lines) do
		local s = M.trim(raw)
		if s:sub(1, 1) == "#" then
			local after_hash = M.trim(s:sub(2))
			if after_hash:sub(1, 9) == "@missing:" then
				local missing_spec = M.trim(after_hash:sub(10))
				apply_simple_line(table_out, missing_spec)
			end
		end
	end

	for _, raw in ipairs(lines) do
		local hash_pos = raw:find("#", 1, true)
		local data = M.trim(hash_pos and raw:sub(1, hash_pos - 1) or raw)
		if data ~= "" then
			apply_simple_line(table_out, data)
		end
	end

	return table_out
end

function M.parse_unicode_data(path)
	path = path or "unicode/UnicodeData.txt"
	local final = {}
	for cp = 0, M.MAX_CODEPOINT do
		final[cp] = { general_category = "Cn" }
	end

	local first = nil
	local f = assert(io.open(path, "r"))
	for line in f:lines() do
		if line ~= "" then
			local params = M.split(line, ";")
			local cp = tonumber(params[1], 16)
			local name = params[2] or ""
			local cate = params[3] or "Cn"

			if first ~= nil then
				if M.ends_with(name, "Last>") then
					for cp_ = first, cp do
						final[cp_].general_category = cate
					end
					first = nil
					goto continue
				else
					f:close()
					error("Expected 'Last>'")
				end
			end

			if M.ends_with(name, "Last>") and first == nil then
				f:close()
				error("Unexpected 'Last>'")
			end

			if M.ends_with(name, "First>") then
				first = cp
			end

			final[cp].general_category = cate
		end
		::continue::
	end
	f:close()

	return final
end

function M.load_binary_property(path, prop, subprop)
	local out = {}
	for cp = 0, M.MAX_CODEPOINT do
		out[cp] = false
	end

	local f = assert(io.open(path, "r"))
	for raw in f:lines() do
		local hash_pos = raw:find("#", 1, true)
		local line = M.trim(hash_pos and raw:sub(1, hash_pos - 1) or raw)
		if line ~= "" then
			local raw_cols = M.split(line, ";")
			local cols = {}
			for i, p in ipairs(raw_cols) do
				cols[i] = M.trim(p)
			end

			local rng = cols[1]
			local name = cols[2]
			local subname = cols[3]

			if name == prop and (subprop == nil or subname == subprop) then
				local lo, hi = parse_hex_range(rng)
				for c = lo, hi do
					out[c] = true
				end
			end
		end
	end
	f:close()

	return out
end

return M
