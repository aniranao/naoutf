CXXFLAGS := 
CMAKEFLAGS := -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_COLOR_DIAGNOSTICS=ON -GNinja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON

CXX := g++

UNICODE_VERSION := latest

.PHONY: unicodedata build all setup clean gen format test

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

unicode/GraphemeBreakTest.txt:
	wget -O $@ https://www.unicode.org/Public/$(UNICODE_VERSION)/ucd/auxiliary/GraphemeBreakTest.txt

gen2/CharWidth.generated.h:
	python3 ./gen/charwidth.py $@

gen2/GraphemeBreak.generated.h:
	python3 ./gen/grapheme_break.py $@

gen2/GraphemeBreakTests.generated.h:
	python3 ./gen/grapheme_gen_test.py $@

gen: unicodedata gen2/GraphemeBreakTests.generated.h gen2/GraphemeBreak.generated.h gen2/CharWidth.generated.h

unicodedata: unicode/emoji-data.txt unicode/DerivedCoreProperties.txt unicode/GraphemeBreakTest.txt unicode/GraphemeBreakProperty.txt unicode/LICENSE unicode/EastAsianWidth.txt unicode/UnicodeData.txt

setup:
	cmake -B build -DCMAKE_CXX_COMPILER=$(CXX) -DCMAKE_CXX_FLAGS="$(CXXFLAGS)" $(CMAKEFLAGS)

build: setup
	cmake --build build

test: build
	./build/libnaoutf_unittests # ctest is also supported

clean:
	rm -rf build

format:
	clang-format -i include/naoutf/*.h lib/*.h lib/*.cpp unittests/*.cpp
	ruff --config gen/pyproject.toml format gen/*.py
