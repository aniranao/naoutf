local parse_format = require("gen_lua.parse_format")

local function cpp_string(s)
	s = s:gsub("\\", "\\\\")
	s = s:gsub('"', '\\"')
	return '"' .. s .. '"'
end

local function cpp_lens(s)
	return "{" .. table.concat(s, ", ") .. "}"
end

local function cpp_cps(cps)
  local hex = {}
  for i, cp in ipairs(cps) do
    hex[i] = string.format("0x%04X", cp)
  end

  return "{" .. table.concat(hex, ", ") .. "}"
end

local function cpp_each_test(case)
	local cps = case[1]
	local lens = case[2]
	local testcase = case[3]
	local comment = case[4]

	return "    {\n"
		.. "        "
		.. cpp_cps(cps)
		.. ",\n"
		.. "        "
		.. cpp_lens(lens)
		.. ",\n"
		.. "        "
		.. cpp_string(testcase)
		.. ",\n"
		.. "        "
		.. cpp_string(comment)
		.. ",\n"
		.. "    },\n"
end

local function sum_sum(s)
	local ret = 0
	for _, val in ipairs(s) do
		ret = ret + val
	end

	return ret
end

local function parse_testcase(testcase)
	local cps = {}
	local lens = {}
	local curr_len = 0

	for _, part in ipairs(parse_format.split(testcase, " ")) do
    print("'" .. part .. "'")
		if part == "÷" then
			if curr_len > 0 then
				lens[#lens + 1] = curr_len
				curr_len = 0
      end
    elseif part == "×" then
      goto continue
    else
      cps[#cps + 1] = tonumber(part, 16)
      curr_len = curr_len + 1
		end
    ::continue::
	end

	assert(curr_len == 0, string.format("testcase must end with '÷': %s", testcase))
	assert(sum_sum(lens) == #cps, string.format("testcase must end with '÷': %s", testcase))

	return {
		cps,
		lens,
	}
end

local function parse_file(path)
	local cases = {}

	local f = assert(io.open(path, "r"))

	for raw in f:lines() do
		local line = parse_format.trim(raw)
		if line == "" or line:sub(1, 1) == '#' then
			goto continue
		end

		local pos = line:find("#")
		local testcase = parse_format.trim(line:sub(0, pos - 1))
		local comment = parse_format.trim(line:sub(pos + 1))

    local d = parse_testcase(testcase)
    cases[#cases + 1] = {d[1], d[2], testcase, comment}

		::continue::
	end

	f:close()

  return cases
end


if not arg or #arg ~= 1 then
	local prog = (arg and arg[0]) or "grapheme_test.lua"
	error(string.format("Invalid argument: %s <file>", prog))
end

local cases = parse_file("unicode/GraphemeBreakTest.txt")

local f = assert(io.open(arg[1], "w"))

f:write("static const EachTest kTests[] = {\n")
for _, case in ipairs(cases) do
  f:write(cpp_each_test(case))
end
f:write("};\n")

f:close()
