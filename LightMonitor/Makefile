# Builds LightMonitor and its unit tests with g++ or clang++ (Linux, macOS).
# On Windows, open LightMonitor.sln in Visual Studio 2022 instead.
#
#   make          build build/LightMonitor
#   make test     build and run the unit tests
#   make scenario build, then run tests/scenario.sh against ../LightSimulator
#   make clean    remove build/

CXXFLAGS ?= -std=c++14 -Wall -Wextra -pedantic -O2
LDLIBS   ?= -pthread

SRC   := LightMonitor
BUILD := build

CORE        := $(SRC)/light.cpp $(SRC)/light.h
APP_SOURCES := $(SRC)/LightMonitor.cpp $(SRC)/light.cpp $(SRC)/hub_client.cpp
TEST_SOURCES := tests/light_tests.cpp $(SRC)/light.cpp

.PHONY: all test scenario clean

all: $(BUILD)/LightMonitor

$(BUILD)/LightMonitor: $(APP_SOURCES) $(CORE) $(SRC)/hub_client.h | $(BUILD)
	$(CXX) $(CXXFLAGS) $(APP_SOURCES) -o $@ $(LDLIBS)

$(BUILD)/light_tests: $(TEST_SOURCES) $(CORE) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(TEST_SOURCES) -o $@ $(LDLIBS)

test: $(BUILD)/light_tests
	./$(BUILD)/light_tests

scenario: $(BUILD)/LightMonitor
	bash tests/scenario.sh $(BUILD)/LightMonitor ../LightSimulator

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)
