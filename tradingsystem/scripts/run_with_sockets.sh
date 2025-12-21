#!/bin/bash
# Script to run trading system with separate processes using sockets

echo "=== Starting Trading System with Socket-Based Architecture ==="
echo ""

# Check if data files exist
if [ ! -f "data/prices.txt" ] || [ ! -f "data/trades.txt" ] || [ ! -f "data/marketdata.txt" ] || [ ! -f "data/inquiries.txt" ]; then
    echo "Generating data files..."
    python3 scripts/generate_data.py
fi

# Check if executables exist
if [ ! -f "file_publisher" ] || [ ! -f "socket_subscriber" ] || [ ! -f "tradingsystem" ]; then
    echo "Building executables..."
    make
fi

echo "Starting file publisher processes in background..."
echo ""

# Start file publishers in background
# Port assignments:
# 5003: trades.txt
# 5004: inquiries.txt  
# 5005: prices.txt
# 5006: marketdata.txt

./file_publisher data/trades.txt 5003 > /tmp/trades_publisher.log 2>&1 &
TRADES_PID=$!
echo "Started trades publisher (PID: $TRADES_PID) on port 5003"

./file_publisher data/inquiries.txt 5004 > /tmp/inquiries_publisher.log 2>&1 &
INQUIRIES_PID=$!
echo "Started inquiries publisher (PID: $INQUIRIES_PID) on port 5004"

./file_publisher data/prices.txt 5005 > /tmp/prices_publisher.log 2>&1 &
PRICES_PID=$!
echo "Started prices publisher (PID: $PRICES_PID) on port 5005"

./file_publisher data/marketdata.txt 5006 > /tmp/marketdata_publisher.log 2>&1 &
MARKETDATA_PID=$!
echo "Started market data publisher (PID: $MARKETDATA_PID) on port 5006"

# Wait a moment for publishers to start
sleep 2

echo ""
echo "Starting socket subscribers for Execution and Streaming services..."
echo ""

# Start socket subscribers for Execution and Streaming
./socket_subscriber 5001 "ExecutionService" > /tmp/execution_subscriber.log 2>&1 &
EXECUTION_SUB_PID=$!
echo "Started execution subscriber (PID: $EXECUTION_SUB_PID) on port 5001"

./socket_subscriber 5002 "StreamingService" > /tmp/streaming_subscriber.log 2>&1 &
STREAMING_SUB_PID=$!
echo "Started streaming subscriber (PID: $STREAMING_SUB_PID) on port 5002"

# Wait a moment for subscribers to connect
sleep 1

echo ""
echo "Starting main trading system..."
echo ""

# Run the main trading system
./tradingsystem

# Cleanup: kill background processes
echo ""
echo "Cleaning up background processes..."
kill $TRADES_PID $INQUIRIES_PID $PRICES_PID $MARKETDATA_PID $EXECUTION_SUB_PID $STREAMING_SUB_PID 2>/dev/null

echo ""
echo "=== Trading System Completed ==="
echo "Check output files in data/ directory: gui.txt, positions.txt, risk.txt, executions.txt, streaming.txt, allinquiries.txt"

