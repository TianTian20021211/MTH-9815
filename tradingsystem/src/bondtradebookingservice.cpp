/**
 * bondtradebookingservice.cpp
 * Bond Trade Booking Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondtradebookingservice.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "boost/date_time/gregorian/gregorian.hpp"

using namespace std;
using namespace boost::gregorian;

// BondTradeBookingService implementation
Trade<Bond>& BondTradeBookingService::GetData(string key) {
  static Trade<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)), "", 0.0, "", 0, BUY);
  auto it = trades.find(key);
  if (it != trades.end()) {
    return it->second;
  }
  return dummy;
}

void BondTradeBookingService::OnMessage(Trade<Bond> &data) {
  string tradeId = data.GetTradeId();
  auto it = trades.find(tradeId);
  if (it != trades.end()) {
    it->second = data;
  } else {
    trades.insert(make_pair(tradeId, data));
  }
  BookTrade(data);
}

void BondTradeBookingService::AddListener(ServiceListener<Trade<Bond>> *listener) {
  listeners.push_back(listener);
}

const vector<ServiceListener<Trade<Bond>>*>& BondTradeBookingService::GetListeners() const {
  return listeners;
}

void BondTradeBookingService::BookTrade(const Trade<Bond> &trade) {
  // Notify all listeners (e.g., PositionService)
  for (auto listener : listeners) {
    if (listener != nullptr) {
      Trade<Bond> nonConstTrade = trade;
      listener->ProcessAdd(nonConstTrade);
    }
  }
}

// BondTradeBookingFileConnector implementation
BondTradeBookingFileConnector::BondTradeBookingFileConnector(const string& filename, BondTradeBookingService* service,
                               const map<string, Bond>& _bonds, int port)
  : FileConnector<Trade<Bond>>(filename, service, port), bonds(_bonds) {}

void BondTradeBookingFileConnector::ReadAndPublish() {
  ifstream file(filename);
  if (!file.is_open()) {
    cerr << "Error opening file: " << filename << endl;
    return;
  }
  
  if (service == nullptr) {
    cerr << "Error: service is null" << endl;
    file.close();
    return;
  }
  
  string line;
  int lineCount = 0;
  while (getline(file, line)) {
    lineCount++;
    if (line.empty()) continue;
    
    try {
      // Format: tradeId productId date time price book quantity side
      istringstream iss(line);
      string tradeId, productId, datePart, timePart, book, sideStr;
      double price;
      long quantity;
      
      if (iss >> tradeId >> productId >> datePart >> timePart >> price >> book >> quantity >> sideStr) {
        string timestamp = datePart + " " + timePart;
        Side side = (sideStr == "BUY") ? BUY : SELL;
        
        // Find the bond
        Bond* bond = nullptr;
        for (auto& pair : bonds) {
          if (pair.second.GetProductId() == productId) {
            bond = &pair.second;
            break;
          }
        }
        
        if (bond != nullptr) {
          Trade<Bond> trade(*bond, tradeId, price, book, quantity, side);
          service->OnMessage(trade);
        } else {
          cerr << "Warning: Bond not found for CUSIP: " << productId << " on line " << lineCount << endl;
        }
      } else {
        cerr << "Warning: Failed to parse line " << lineCount << ": " << line << endl;
      }
    } catch (const exception& e) {
      cerr << "Error processing line " << lineCount << ": " << e.what() << endl;
    } catch (...) {
      cerr << "Unknown error processing line " << lineCount << endl;
    }
  }
  
  file.close();
}

// BondTradeBookingSocketConnector implementation
BondTradeBookingSocketConnector::BondTradeBookingSocketConnector(const string& host, int port, BondTradeBookingService* service,
                                  const map<string, Bond>& _bonds)
  : SocketSubscriberConnector<Trade<Bond>>(host, port, service), bonds(_bonds) {}

void BondTradeBookingSocketConnector::ConnectAndSubscribe() {
  int sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd < 0) {
    cerr << "Error creating socket for trades" << endl;
    return;
  }
  
  struct sockaddr_in serv_addr;
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_port = htons(port);
  inet_pton(AF_INET, host.c_str(), &serv_addr.sin_addr);
  
  cout << "Connecting to trade publisher on " << host << ":" << port << "..." << endl;
  
  if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
    cerr << "Error connecting to trade publisher on " << host << ":" << port << endl;
    close(sockfd);
    return;
  }
  
  cout << "Connected! Receiving trades..." << endl;
  
  // Read data line by line
  char buffer[4096];
  string lineBuffer;
  int processedCount = 0;
  
  while (true) {
    int n = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
    if (n <= 0) {
      break;
    }
    
    buffer[n] = '\0';
    lineBuffer += string(buffer);
    
    // Process complete lines
    size_t pos;
    while ((pos = lineBuffer.find('\n')) != string::npos) {
      string line = lineBuffer.substr(0, pos);
      lineBuffer = lineBuffer.substr(pos + 1);
      
      if (line.empty()) continue;
      
      try {
        istringstream iss(line);
        string tradeId, productId, datePart, timePart, book, sideStr;
        double price;
        long quantity;
        
        // Format: tradeId productId date time price book quantity side
        if (iss >> tradeId >> productId >> datePart >> timePart >> price >> book >> quantity >> sideStr) {
          Side side = (sideStr == "BUY") ? BUY : SELL;
          
          // Find the bond
          Bond* bond = nullptr;
          for (auto& pair : bonds) {
            if (pair.second.GetProductId() == productId) {
              bond = &pair.second;
              break;
            }
          }
          
          if (bond != nullptr && service != nullptr) {
            Trade<Bond> trade(*bond, tradeId, price, book, quantity, side);
            service->OnMessage(trade);
            processedCount++;
          }
        }
      } catch (const exception& e) {
        cerr << "Error parsing trade line: " << e.what() << endl;
      }
    }
  }
  
  cout << "Total trades processed: " << processedCount << endl;
  close(sockfd);
}

