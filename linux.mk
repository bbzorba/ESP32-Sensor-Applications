# Linux (and WSL) defaults for the top-level Makefile. Included by Makefile
# before its Windows/Mac defaults; does nothing on Windows.
# Override from the environment, e.g.:
#   IDF_PATH=/root/esp/esp-idf-v5.4.2 PROJECT_DIR=$(pwd)/LED_blink make build
ifneq ($(OS),Windows_NT)
ifeq ($(shell uname -s),Linux)
IDF_PATH    ?= $(HOME)/esp/esp-idf-v5.4.2
IDF_PYTHON  ?= python3
PROJECT_DIR ?= $(CURDIR)/hc_sr04_ultrasonic_distance
PORT        ?= /dev/ttyUSB0
endif
endif
