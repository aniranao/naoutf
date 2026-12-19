local cpp_gen = require("gen_lua.cpp_gen")
local parse_format = require("gen_lua.parse_format")

local GraphemeProperty = {
	Other = 0, --{ val = 0,  name = ""                   },
	CR = 1, --{ val = 1,  name = "CR",                },
	LF = 2, --{ val = 2,  name = "LF"                 },
	Control = 3, --{ val = 3,  name = "Control"            },
	Extend = 4, --{ val = 4,  name = "Extend"             },
	ZWJ = 5, --{ val = 5,  name = "ZWJ"                },
	Regional_Indicator = 6, --{ val = 6,  name = "Regional_Indicator" },
	Prepend = 7, --{ val = 7,  name = "Prepend"            },
	SpacingMark = 8, --{ val = 8,  name = "SpacingMark"        },
	L = 9, --{ val = 9,  name = "L"                  },
	T = 10, --{ val = 10, name = "T"                  },
	V = 11, --{ val = 11, name = "V"                  },
	LV = 12, --{ val = 12, name = "LV"                 },
	LVT = 13, --{ val = 13, name = "LVT"                },
}

local function from_prop_name(prop_name)
	if GraphemeProperty[prop_name] then
		return GraphemeProperty[prop_name]
	else
		return GraphemeProperty.Other
	end
end

local InCB = {
	InCBNone = 0,
	Linker = 1,
	Extend = 2,
	Consonant = 3,
}

local kInCBPropMask = 0x30
local kExtendedPictographicMask = 0x80
local kGraphemePropMask = 0x0F

local function to_int_bool(t)
	return t and 1 or 0
end

local function get_prop()
	local grapheme_props = parse_format.parse_ucd_simple("unicode/GraphemeBreakProperty.txt")
	local incb_consonants = parse_format.load_binary_property("unicode/DerivedCoreProperties.txt", "InCB", "Consonant")
	local incb_linkers = parse_format.load_binary_property("unicode/DerivedCoreProperties.txt", "InCB", "Linker")
	local incb_extends = parse_format.load_binary_property("unicode/DerivedCoreProperties.txt", "InCB", "Extend")
	local ext_pics = parse_format.load_binary_property("unicode/emoji-data.txt", "Extended_Pictographic")

	local result = {}

	for cp = 0, parse_format.MAX_CODEPOINT do
		local prop = (grapheme_props[cp] and grapheme_props[cp][1]) or ""
		local incb_linker = incb_linkers[cp]
		local incb_extend = incb_extends[cp]
		local incb_con = incb_consonants[cp]
		local ext_pic = ext_pics[cp]

		assert((to_int_bool(incb_extend) + to_int_bool(incb_con) + to_int_bool(incb_linker)) < 2)

		local ret = from_prop_name(prop)

		if incb_linker then
			ret = ret | (InCB.Linker << 4)
		elseif incb_extend then
			ret = ret | (InCB.Extend << 4)
		elseif incb_con then
			ret = ret | (InCB.Consonant << 4)
		end

		if ext_pic then
			ret = ret | kExtendedPictographicMask
		end

		result[cp] = ret
	end

	return result
end

if not arg or #arg ~= 1 then
	local prog = (arg and arg[0]) or "grapheme_break.lua"
	error(string.format("Invalid argument: %s <file>", prog))
end

local table = get_prop()
local major, minor = cpp_gen.build_major_minor(table)

local file = assert(io.open(arg[1], "w"))
cpp_gen.write_cpp_table(file, "kGraphemePropertiesMajor", major)
cpp_gen.write_cpp_table(file, "kGraphemePropertiesMinor", minor)
file:close()
