# Makefile for Trading System
# MTH 9815 Final Project

CXX = g++
# Boost paths for Homebrew installation
BOOST_ROOT = /opt/homebrew/opt/boost
BOOST_INCLUDE = $(BOOST_ROOT)/include
BOOST_LIB = $(BOOST_ROOT)/lib
CXXFLAGS = -std=c++11 -Wall -O2 -I$(BOOST_INCLUDE) -Iinclude
BOOST_LIBS = -L$(BOOST_LIB) -lboost_date_time
LIBS = $(BOOST_LIBS)

# Directories
SRC_DIR = src
INCLUDE_DIR = include
DATA_DIR = data
SCRIPTS_DIR = scripts
BUILD_DIR = build

# Source files (in src/)
SOURCES = $(SRC_DIR)/main.cpp \
          $(SRC_DIR)/bondpricingservice.cpp \
          $(SRC_DIR)/bondmarketdataservice.cpp \
          $(SRC_DIR)/bondpositionservice.cpp \
          $(SRC_DIR)/bondriskservice.cpp \
          $(SRC_DIR)/bondtradebookingservice.cpp \
          $(SRC_DIR)/bondinquiryservice.cpp \
          $(SRC_DIR)/bondexecutionservice.cpp \
          $(SRC_DIR)/bondstreamingservice.cpp \
          $(SRC_DIR)/bondalgoexecutionservice.cpp \
          $(SRC_DIR)/bondalgostreamingservice.cpp \
          $(SRC_DIR)/guiservice.cpp \
          $(SRC_DIR)/bondhistoricaldataservice.cpp \
          $(SRC_DIR)/bondexecutionsocketconnector.cpp \
          $(SRC_DIR)/bondstreamingsocketconnector.cpp

# Object files (in build/)
OBJECTS = $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)

# Target executables
TARGET = tradingsystem
FILE_PUBLISHER = file_publisher
SOCKET_SUBSCRIBER = socket_subscriber

# Create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Default target
all: $(BUILD_DIR) $(TARGET) $(FILE_PUBLISHER) $(SOCKET_SUBSCRIBER)

# Build main executable
$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJECTS) $(LIBS)

# Build file publisher
$(FILE_PUBLISHER): $(SRC_DIR)/file_publisher.cpp
	$(CXX) $(CXXFLAGS) -o $(FILE_PUBLISHER) $(SRC_DIR)/file_publisher.cpp

# Build socket subscriber
$(SOCKET_SUBSCRIBER): $(SRC_DIR)/socket_subscriber.cpp
	$(CXX) $(CXXFLAGS) -o $(SOCKET_SUBSCRIBER) $(SRC_DIR)/socket_subscriber.cpp

# Compile source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Generate data files
data: $(SCRIPTS_DIR)/generate_data.py
	python3 $(SCRIPTS_DIR)/generate_data.py

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR)
	rm -f $(TARGET) $(FILE_PUBLISHER) $(SOCKET_SUBSCRIBER)
	rm -f $(DATA_DIR)/*.txt
	rm -f /tmp/*_pid /tmp/*_publisher.log /tmp/*_subscriber.log

# Run the system (after generating data) - uses socket connectors with file publishers
run: data $(TARGET) $(FILE_PUBLISHER) $(SOCKET_SUBSCRIBER)
	@echo "Starting file publisher processes..."
	@./$(FILE_PUBLISHER) $(DATA_DIR)/trades.txt 5003 > /tmp/trades_publisher.log 2>&1 & echo $$! > /tmp/trades_pid
	@./$(FILE_PUBLISHER) $(DATA_DIR)/inquiries.txt 5004 > /tmp/inquiries_publisher.log 2>&1 & echo $$! > /tmp/inquiries_pid
	@./$(FILE_PUBLISHER) $(DATA_DIR)/prices.txt 5005 > /tmp/prices_publisher.log 2>&1 & echo $$! > /tmp/prices_pid
	@./$(FILE_PUBLISHER) $(DATA_DIR)/marketdata.txt 5006 > /tmp/marketdata_publisher.log 2>&1 & echo $$! > /tmp/marketdata_pid
	@echo "Starting socket subscribers..."
	@./$(SOCKET_SUBSCRIBER) 5001 "ExecutionService" > /tmp/execution_subscriber.log 2>&1 & echo $$! > /tmp/execution_sub_pid
	@./$(SOCKET_SUBSCRIBER) 5002 "StreamingService" > /tmp/streaming_subscriber.log 2>&1 & echo $$! > /tmp/streaming_sub_pid
	@sleep 2
	@echo "Running main trading system..."
	@./$(TARGET) || true
	@echo "Cleaning up processes..."
	@kill $$(cat /tmp/trades_pid /tmp/inquiries_pid /tmp/prices_pid /tmp/marketdata_pid /tmp/execution_sub_pid /tmp/streaming_sub_pid 2>/dev/null) 2>/dev/null || true
	@rm -f /tmp/*_pid /tmp/*_publisher.log /tmp/*_subscriber.log

# Run the system with socket-based separate processes
run-sockets: data $(TARGET) $(FILE_PUBLISHER) $(SOCKET_SUBSCRIBER)
	$(SCRIPTS_DIR)/run_with_sockets.sh

.PHONY: all clean data run run-sockets
