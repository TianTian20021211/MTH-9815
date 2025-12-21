/**
 * main.cpp
 * Main program to wire up all services and run the trading system
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bonds.hpp"
#include "bondpricingservice.hpp"
#include "bondmarketdataservice.hpp"
#include "bondtradebookingservice.hpp"
#include "bondpositionservice.hpp"
#include "bondriskservice.hpp"
#include "bondalgoexecutionservice.hpp"
#include "bondalgostreamingservice.hpp"
#include "guiservice.hpp"
#include "bondexecutionservice.hpp"
#include "bondstreamingservice.hpp"
#include "bondinquiryservice.hpp"
#include "bondhistoricaldataservice.hpp"
#include "bondexecutionsocketconnector.hpp"
#include "bondstreamingsocketconnector.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <stdexcept>
#include <exception>
#include <cstring>

using namespace std;

int main() {
  try {
    cout << "Initializing Trading System..." << endl;
    
    // Get bond data
    cout << "Getting bond data..." << endl;
    map<string, Bond> bonds = BondService::GetBonds();
    cout << "Loaded " << bonds.size() << " bonds" << endl;
    
    // Initialize services
    cout << "Initializing BondPricingService..." << endl;
    BondPricingService pricingService;
    cout << "Initializing BondMarketDataService..." << endl;
    BondMarketDataService marketDataService;
    cout << "Initializing BondTradeBookingService..." << endl;
    BondTradeBookingService tradeBookingService;
    cout << "Initializing BondPositionService..." << endl;
    BondPositionService positionService;
    cout << "Initializing BondRiskService..." << endl;
    BondRiskService riskService;
    riskService.SetPositionService(&positionService);
    cout << "Initializing BondExecutionService..." << endl;
    BondExecutionService executionService(&tradeBookingService);
    cout << "Initializing BondStreamingService..." << endl;
    BondStreamingService streamingService;
    cout << "Initializing BondInquiryService..." << endl;
    BondInquiryService inquiryService;
    cout << "Initializing GUIService..." << endl;
    GUIService guiService("data/gui.txt");
    cout << "Services initialized" << endl;
  
  // Initialize algo services
  BondAlgoExecutionService algoExecutionService(&executionService);
  BondAlgoStreamingService algoStreamingService(&streamingService);
  
    // Initialize historical data services
    BondHistoricalPositionService historicalPositionService("data/positions.txt", &positionService);
    BondHistoricalRiskService historicalRiskService("data/risk.txt", bonds, &riskService);
    BondHistoricalExecutionService historicalExecutionService("data/executions.txt");
    BondHistoricalStreamingService historicalStreamingService("data/streaming.txt");
    BondHistoricalInquiryService historicalInquiryService("data/allinquiries.txt");
  
    // Wire up listeners: TradeBooking -> Position
    cout << "Wiring TradeBooking -> Position listener..." << endl;
    BondPositionServiceListener positionListener(&positionService);
    tradeBookingService.AddListener(&positionListener);
    
    // Wire up listeners: Position -> Risk
    cout << "Wiring Position -> Risk listener..." << endl;
    BondRiskServiceListener riskListener(&riskService, &positionService);
    positionService.AddListener(&riskListener);
    
    // Wire up listeners: MarketData -> AlgoExecution
    cout << "Wiring MarketData -> AlgoExecution listener..." << endl;
    BondAlgoExecutionServiceListener algoExecutionListener(&algoExecutionService, &marketDataService, &executionService);
    marketDataService.AddListener(&algoExecutionListener);
    
    // Wire up listeners: AlgoExecution -> Execution
    cout << "Wiring AlgoExecution -> Execution listener..." << endl;
    BondExecutionServiceListener executionListener(&executionService);
    // Note: This would be wired when AlgoExecution creates orders
    
    // Wire up listeners: Pricing -> AlgoStreaming
    cout << "Wiring Pricing -> AlgoStreaming listener..." << endl;
    BondAlgoStreamingServiceListener algoStreamingListener(&algoStreamingService, &streamingService);
    pricingService.AddListener(&algoStreamingListener);
    
    // Wire up listeners: Pricing -> GUI
    cout << "Wiring Pricing -> GUI listener..." << endl;
    GUIServiceListener guiListener(&guiService);
    pricingService.AddListener(&guiListener);
    
    // Wire up listeners: Execution -> TradeBooking (already done via constructor)
    
    // Wire up listeners: Historical Data
    cout << "Wiring Historical Data listeners..." << endl;
    BondHistoricalPositionListener historicalPositionListener(&historicalPositionService);
    positionService.AddListener(&historicalPositionListener);
    
    BondHistoricalRiskListener historicalRiskListener(&historicalRiskService);
    riskService.AddListener(&historicalRiskListener);
    
    BondHistoricalExecutionListener historicalExecutionListener(&historicalExecutionService);
    executionService.AddListener(&historicalExecutionListener);
    
    BondHistoricalStreamingListener historicalStreamingListener(&historicalStreamingService);
    streamingService.AddListener(&historicalStreamingListener);
    
    BondHistoricalInquiryListener historicalInquiryListener(&historicalInquiryService);
    inquiryService.AddListener(&historicalInquiryListener);
    
    // Set up inquiry connector
    cout << "Setting up inquiry connector..." << endl;
    BondInquiryConnector inquiryConnector(&inquiryService);
    inquiryService.SetConnector(&inquiryConnector);
    
    // Set up socket connectors for Execution and Streaming
    cout << "Setting up socket connectors..." << endl;
    BondExecutionSocketConnector executionSocketConnector(5001);
    executionService.SetConnector(&executionSocketConnector);
    
    BondStreamingSocketConnector streamingSocketConnector(5002);
    streamingService.SetConnector(&streamingSocketConnector);
    
    cout << "All listeners wired" << endl;
  
    // Set up socket connectors to receive data from separate file_publisher processes
    cout << "Starting data flow via sockets..." << endl;
    cout << "Waiting for file_publisher processes to be ready..." << endl;
    
    // Wait a moment for publishers to be ready
    this_thread::sleep_for(chrono::seconds(1));
    
    // Use socket connectors to receive data from file_publisher processes
    // Port assignments:
    // 5003: trades.txt
    // 5004: inquiries.txt
    // 5005: prices.txt
    // 5006: marketdata.txt
    
    // Connect to trades publisher
    cout << "Connecting to trades publisher on port 5003..." << endl;
    BondTradeBookingSocketConnector tradeSocketConnector("127.0.0.1", 5003, &tradeBookingService, bonds);
    tradeSocketConnector.ConnectAndSubscribe();
    cout << "Trades processed" << endl;
    
    // Connect to inquiries publisher
    cout << "Connecting to inquiries publisher on port 5004..." << endl;
    BondInquirySocketConnector inquirySocketConnector("127.0.0.1", 5004, &inquiryService, bonds);
    inquirySocketConnector.ConnectAndSubscribe();
    cout << "Inquiries processed" << endl;
    
    // Connect to prices publisher
    cout << "Connecting to prices publisher on port 5005..." << endl;
    BondPricingSocketConnector pricingSocketConnector("127.0.0.1", 5005, &pricingService, bonds);
    pricingSocketConnector.ConnectAndSubscribe();
    cout << "Prices processed" << endl;
    
    // Connect to market data publisher
    cout << "Connecting to market data publisher on port 5006..." << endl;
    BondMarketDataSocketConnector marketDataSocketConnector("127.0.0.1", 5006, &marketDataService, bonds);
    marketDataSocketConnector.ConnectAndSubscribe();
    cout << "Market data processed" << endl;
    
    cout << "Trading system completed processing." << endl;
    
  } catch (const exception& e) {
    cerr << "Error: " << e.what() << endl;
    return 1;
  } catch (...) {
    cerr << "Unknown error occurred" << endl;
    return 1;
  }
  
  return 0;
}

