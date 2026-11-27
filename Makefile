CXXFLAGS :=  -fno-exceptions -fno-rtti -fsanitize=undefined,address
CCFLAGS := -fsanitize=undefined,address

CMAKEFLAGS := -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_COLOR_DIAGNOSTICS=ON -GNinja -DCMAKE_LINKER_TYPE=LLD -DCMAKE_BUILD_TYPE=Debug

CC := clang
CXX := clang++

UNICODE_VERSION := latest

.PHONY: unicodedata build all setup clean gen

all: unicodedata gen build

unicode/LICENSE:
	wget -O $@ https://www.unicode.org/license.txt

unicode/EastAsianWidth.txt:
	wget -O $@ https://www.unicode.org/Public/$(UNICODE_VERSION)/ucd/EastAsianWidth.txt

unicode/UnicodeData.txt:
	wget -O $@ https://www.unicode.org/Public/$(UNICODE_VERSION)/ucd/UnicodeData.txt

unicode/DerivedCoreProperties.txt:
	wget -O $@ https://www.unicode.org/Public/$(UNICODE_VERSION)/ucd/DerivedCoreProperties.txt

unicode/GraphemeBreakProperty.txt:
	wget -O $@ https://www.unicode.org/Public/$(UNICODE_VERSION)/ucd/auxiliary/GraphemeBreakProperty.txt

unicode/emoji-data.txt:
	wget -O $@ https://www.unicode.org/Public/$(UNICODE_VERSION)/ucd/emoji/emoji-data.txt

gen2/CharWidth.generated.h:
	./gen/charwidth.py $@

gen: gen2/CharWidth.generated.h

unicodedata: unicode/GraphemeBreakProperty.txt unicode/LICENSE unicode/EastAsianWidth.txt unicode/UnicodeData.txt

setup:
	cmake -B build -DCMAKE_CXX_COMPILER=$(CXX) -DCMAKE_C_COMPILER=$(CC) -DCMAKE_CXX_FLAGS="$(CXXFLAGS)" -DCMAKE_C_FLAGS="$(CCFLAGS)" $(CMAKEFLAGS)

build: setup
	cmake --build build

clean:
	rm -rf build
