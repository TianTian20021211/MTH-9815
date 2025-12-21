# Bond Trading System for US Treasuries

**Author:** Tian Tian  
**Course:** MTH 9815 - Software Engineering for Finance  
**Institution:** Baruch College, MFE Program  
**Project:** Final Project - A Trading System

---

## What is This Project?

This is a comprehensive bond trading system for US Treasury securities that implements a **Service-Oriented Architecture (SOA)** with socket-based inter-process communication. The system processes millions of price updates, trades, market data, and inquiries through 12 specialized services, tracking positions, calculating risk, and generating historical data.

### Key Capabilities

- **Real-time Price Processing**: Handles 7,000,000 price updates across 7 securities
- **Order Book Management**: Processes 7,000,000 market data updates with 5-level depth
- **Trade Execution**: Executes orders and books trades across multiple books
- **Position Tracking**: Maintains positions per book and aggregate positions
- **Risk Calculation**: Computes PV01 risk for individual securities and bucketed sectors
- **Inquiry Workflow**: Manages customer inquiries through RECEIVED → QUOTED → DONE states
- **Historical Data**: Persists all trading activity with millisecond-precision timestamps

---

## Project Structure

```
tradingsystem/
├── include/          # Header files (.hpp) - 28 files
│   ├── bonds.hpp
│   ├── bondpricingservice.hpp
│   ├── bondmarketdataservice.hpp
│   └── ... (all service headers)
│
├── src/              # Source files (.cpp) - 17 files
│   ├── main.cpp
│   ├── bondpricingservice.cpp
│   └── ... (all service implementations)
│
├── data/             # Data files (.txt)
│   ├── prices.txt        # Input: 7M price updates
│   ├── trades.txt         # Input: 70 trades
│   ├── marketdata.txt     # Input: 7M order book updates
│   ├── inquiries.txt      # Input: 70 inquiries
│   ├── gui.txt            # Output: GUI updates
│   ├── positions.txt      # Output: Position data
│   ├── risk.txt           # Output: Risk calculations
│   ├── executions.txt     # Output: Execution orders
│   ├── streaming.txt      # Output: Price streams
│   └── allinquiries.txt   # Output: Inquiry history
│
├── scripts/          # Utility scripts
│   ├── generate_data.py   # Generates input data files
│   ├── run_with_sockets.sh
│   └── view_results.sh
│
├── build/            # Build artifacts (auto-generated)
├── makefile          # Build configuration
└── README.md         # This file
```

---

## What Does the System Do?

The system simulates a complete bond trading workflow:

### 1. **Data Ingestion** (Input Flow)
- Reads price data, trades, market data, and inquiries from files
- Uses separate `file_publisher` processes that read files and publish via TCP sockets
- Main system subscribes to sockets and receives data through specialized connectors

### 2. **Price Processing**
- **BondPricingService**: Receives prices, calculates mid and spread
- **BondAlgoStreamingService**: Listens to prices, creates two-way quotes with alternating visible sizes (1M/2M), hidden size = 2× visible
- **BondStreamingService**: Publishes price streams via socket to separate process
- **GUIService**: Throttled display service (300ms intervals, first 100 updates only)

### 3. **Market Data Processing**
- **BondMarketDataService**: Receives order book updates (5 levels deep on bid/offer)
- **BondAlgoExecutionService**: Monitors spreads, aggresses top of book when spread is tightest (1/128th), alternates between bid/offer sides, sends orders to BondExecutionService via ServiceListener
- **BondExecutionService**: Executes orders, creates trades, cycles through books (TRSY1, TRSY2, TRSY3), sends trades to BondTradeBookingService
- **BondTradeBookingService**: Books trades to specific books

### 4. **Position & Risk Management**
- **BondPositionService**: Tracks positions per book and calculates aggregate positions
- **BondRiskService**: Calculates PV01 risk for each security and bucketed sectors:
  - **FrontEnd**: 2Y, 3Y
  - **Belly**: 5Y, 7Y, 10Y
  - **LongEnd**: 20Y, 30Y

### 5. **Inquiry Management**
- **BondInquiryService**: Processes customer inquiries
- Workflow: RECEIVED → (sends quote of 100) → QUOTED → DONE

### 6. **Historical Data Persistence**
- **BondHistoricalDataService**: Five separate services that persist:
  - Positions (per-book and aggregate)
  - Risk (per-security and bucketed)
  - Executions
  - Streaming quotes
  - Inquiries

---

## How Does It Work?

### Architecture Overview

The system follows a **Service-Oriented Architecture** with three key components:

1. **Services**: Core business logic (e.g., `BondPricingService`, `BondPositionService`)
2. **ServiceListeners**: Decoupled communication between services
3. **Connectors**: Data flow from external sources (files, sockets) into services

### Data Flow Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                    Input Data Flow                           │
└─────────────────────────────────────────────────────────────┘

File (data/*.txt)
    ↓
file_publisher (separate process)
    ↓
TCP Socket (ports 5003-5006)
    ↓
Socket Connector (in main system)
    ↓
Service.OnMessage()
    ↓
ServiceListener → Next Service
```

```
┌─────────────────────────────────────────────────────────────┐
│                   Output Data Flow                           │
└─────────────────────────────────────────────────────────────┘

Service
    ↓
Socket Connector
    ↓
TCP Socket (ports 5001-5002)
    ↓
socket_subscriber (separate process)
    ↓
Prints/Logs
```

### Service Communication Pattern

Services communicate through **ServiceListener** pattern (no direct references):

```
BondTradeBookingService
    ↓ (ServiceListener: AddTrade)
BondPositionService
    ↓ (ServiceListener: AddPosition)
BondRiskService
    ↓ (ServiceListener)
BondHistoricalPositionService → data/positions.txt
BondHistoricalRiskService → data/risk.txt

BondMarketDataService
    ↓ (ServiceListener)
BondAlgoExecutionService
    ↓ (ServiceListener: ExecuteOrder)
BondExecutionService
    ↓ (creates trades)
BondTradeBookingService

BondPricingService
    ↓ (ServiceListener)
BondAlgoStreamingService
    ↓ (ServiceListener: PublishPrice)
BondStreamingService
    ↓ (ServiceListener)
BondHistoricalStreamingService → data/streaming.txt

BondPricingService
    ↓ (ServiceListener: throttled)
GUIService → data/gui.txt
```

### Socket Port Assignments

**Input (file_publisher → main system):**
- Port 5003: trades.txt
- Port 5004: inquiries.txt
- Port 5005: prices.txt
- Port 5006: marketdata.txt

**Output (main system → socket_subscriber):**
- Port 5001: ExecutionService
- Port 5002: StreamingService

### Key Implementation Details

1. **Fractional Price Notation**: US Treasury prices use format `100-xyz` where:
   - `xy` = 32nds (0-31)
   - `z` = 256ths (0-7)
   - Special: `100-25+` = 100.796875 (z=4 represented as +)

2. **Price Oscillation**: Prices oscillate between 99 and 101 in 1/256th increments

3. **Spread Behavior**:
   - Pricing: Oscillates between 1/128 and 1/64
   - Market Data: Cycles 1/128 → 1/64 → 3/128 → 1/32 → back

4. **Algo Execution**: Only aggresses when spread is at tightest (1/128th)

5. **Throttling**: GUIService updates throttled to 300ms, limited to first 100 updates

---

## How to Use

### Prerequisites

- **C++11** compatible compiler (g++ recommended)
- **Boost libraries** (boost_date_time)
  - On macOS with Homebrew: `brew install boost`
  - Path: `/opt/homebrew/opt/boost`
- **Python 3** (for data generation)

### Quick Start

```bash
# 1. Generate input data files (creates data/*.txt)
make data

# 2. Build the system
make

# 3. Run the system (automatically starts publishers/subscribers)
make run
```

### Build Targets

- `make` or `make all` - Build all executables
- `make data` - Generate input data files
- `make clean` - Remove build artifacts and data files
- `make run` - Generate data, build, and run the system
- `make run-sockets` - Run with socket-based architecture (alternative)

### View Results

After running, output files are in `data/` directory:

```bash
# List all output files
ls -lh data/*.txt

# View specific output
head -20 data/gui.txt
head -20 data/positions.txt
head -20 data/risk.txt

# Use the results viewer script
./scripts/view_results.sh
```

### Output File Formats

All output files use:
- **Timestamps**: Millisecond precision (`YYYY-MM-DD HH:MM:SS.mmm`)
- **Fractional Notation**: Prices in `100-xyz` format
- **CSV Format**: Comma-separated values

**Example Output:**
```
2025-12-03 16:33:28.365,912828XJ8,100-001,0-001
2025-12-03 16:33:28.365,912828XJ8,TRSY1,1000000
2025-12-03 16:33:28.365,912828XJ8,AGGREGATE,1000000
```

---

## System Components

### Core Services (12 Total)

1. **BondPricingService** - Manages internal prices
2. **BondMarketDataService** - Handles order book data
3. **BondTradeBookingService** - Books trades to books
4. **BondPositionService** - Tracks positions
5. **BondRiskService** - Calculates risk
6. **BondExecutionService** - Executes orders
7. **BondStreamingService** - Publishes price streams
8. **BondInquiryService** - Manages inquiries
9. **BondAlgoExecutionService** - Algorithmic execution
10. **BondAlgoStreamingService** - Algorithmic streaming
11. **GUIService** - Throttled GUI updates
12. **BondHistoricalDataService** - Data persistence (5 sub-services)

### Bond Securities (7 Total)

| Tenor | CUSIP      | Coupon  | Maturity Date |
|-------|------------|---------|---------------|
| 2Y    | 912828XJ8  | 4.625%  | 2027-12-15    |
| 3Y    | 912828XK5  | 4.75%   | 2028-12-15    |
| 5Y    | 912828XL3  | 4.875%  | 2030-12-15    |
| 7Y    | 912828XM1  | 5.0%    | 2032-12-15    |
| 10Y   | 912828XN9  | 5.125%  | 2035-12-15    |
| 20Y   | 912828XP4  | 5.25%   | 2045-12-15    |
| 30Y   | 912828XQ2  | 5.375%  | 2055-12-15    |

**Ticker:** T (for all securities)

### Data Volumes

- **Prices**: 1,000,000 per security (7,000,000 total)
- **Trades**: 10 per security (70 total)
- **Market Data**: 1,000,000 per security (7,000,000 total)
- **Inquiries**: 10 per security (70 total)

---

## Technical Details

### Code Organization

- **Headers**: All declarations in `include/` directory
- **Implementations**: All definitions in `src/` directory
- **Separation**: Clean separation of interface and implementation
- **Build**: Object files in `build/` directory

### Design Patterns

- **Service-Oriented Architecture**: Services are independent, decoupled components
- **Observer Pattern**: ServiceListener pattern for event-driven communication
- **Connector Pattern**: Connectors handle data flow from external sources
- **Strategy Pattern**: Different connectors for different data sources (file, socket)

### Key Features

- **No Direct Dependencies**: Services communicate only through ServiceListeners
- **Socket-Based IPC**: Separate processes communicate via TCP sockets
- **Fractional Price Handling**: Complete support for US Treasury price notation
- **Millisecond Timestamps**: All data timestamped with millisecond precision
- **Aggregate Calculations**: Positions and risks aggregated across books and sectors

---

## Author Information

**Name:** Tian Tian  
**Program:** Master of Financial Engineering (MFE)  
**Institution:** Baruch College, City University of New York  
**Course:** MTH 9815 - Software Engineering for Finance  
**Project:** Final Project - A Trading System  
**Date:** December 2025

---

## License

This project is part of the MTH 9815 course requirements at Baruch College.
