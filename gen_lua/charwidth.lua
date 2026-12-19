local cpp_gen = require("gen_lua.cpp_gen")
local parse_format = require("gen_lua.parse_format")

local A_MASK = 0x4 -- 0b100
local WIDE_MASK = 0x3 -- 0b11

local ZERO_WIDTH_CATEGORIES = {
	Mn = true,
	Me = true,
	Zl = true,
	Zp = true,
	Cc = true,
	Cf = true,
	Cs = true,
}

-- note: 1, 2, or 0b1xx (ambiguous)
local function get_width()
	local eaw = parse_format.parse_ucd_simple("unicode/EastAsianWidth.txt")
	local unicode_data = parse_format.parse_unicode_data()
	local ignorable =
		parse_format.load_binary_property("unicode/DerivedCoreProperties.txt", "Default_Ignorable_Code_Point")

	local ret = {}
	for cp = 0, parse_format.MAX_CODEPOINT do
		local eaw_cat = (eaw[cp] and eaw[cp][1]) or ""
		local width = (eaw_cat == "W" or eaw_cat == "F") and 2 or 1

		local gc = unicode_data[cp] and unicode_data[cp].general_category
		if ZERO_WIDTH_CATEGORIES[gc] or ignorable[cp] then
			width = 0
		end

		if cp == 0x00AD then -- so special ...
			width = 1
		end

		if eaw_cat == "A" and width ~= 0 then
			width = width | A_MASK
		end

		ret[cp] = width
	end

	return ret
end

if not arg or #arg ~= 1 then
	local prog = (arg and arg[0]) or "gen_char_width.lua"
	error(string.format("Invalid argument: %s <file>", prog))
end

local data = get_width()
local major, minor = cpp_gen.build_major_minor(data)

local file = assert(io.open(arg[1], "w"))
cpp_gen.write_static_constants(file, {
	{ name = "kAMask", value = A_MASK },
	{ name = "kWMask", value = WIDE_MASK },
}, { hex_digits = 2, ctype = "uint8_t" })
cpp_gen.write_cpp_table(file, "kMajorCharWidth", major)
cpp_gen.write_cpp_table(file, "kMinorCharWidth", minor)
file:close()
