/**
 * bondmarketdataservice.cpp
 * Bond Market Data Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondmarketdataservice.hpp"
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

// BondMarketDataService implementation
OrderBook<Bond>& BondMarketDataService::GetData(string key) {
  static OrderBook<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)), vector<Order>(), vector<Order>());
  auto it = orderBooks.find(key);
  if (it != orderBooks.end()) {
    return it->second;
  }
  return dummy;
}

void BondMarketDataService::OnMessage(OrderBook<Bond> &data) {
  string productId = data.GetProduct().GetProductId();
  auto it = orderBooks.find(productId);
  if (it != orderBooks.end()) {
    it->second = data;
  } else {
    orderBooks.insert(make_pair(productId, data));
  }
  
  // Notify all listeners
  for (auto listener : listeners) {
    listener->ProcessAdd(data);
  }
}

void BondMarketDataService::AddListener(ServiceListener<OrderBook<Bond>> *listener) {
  listeners.push_back(listener);
}

const vector<ServiceListener<OrderBook<Bond>>*>& BondMarketDataService::GetListeners() const {
  return listeners;
}

const BidOffer& BondMarketDataService::GetBestBidOffer(const string &productId) {
  static BidOffer dummy(Order(0, 0, BID), Order(0, 0, OFFER));
  auto it = orderBooks.find(productId);
  if (it != orderBooks.end()) {
    const vector<Order>& bidStack = it->second.GetBidStack();
    const vector<Order>& offerStack = it->second.GetOfferStack();
    if (!bidStack.empty() && !offerStack.empty()) {
      static BidOffer best(bidStack[0], offerStack[0]);
      return best;
    }
  }
  return dummy;
}

const OrderBook<Bond>& BondMarketDataService::AggregateDepth(const string &productId) {
  static OrderBook<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)), vector<Order>(), vector<Order>());
  auto it = orderBooks.find(productId);
  if (it != orderBooks.end()) {
    return it->second;
  }
  return dummy;
}

// BondMarketDataFileConnector implementation
BondMarketDataFileConnector::BondMarketDataFileConnector(const string& filename, BondMarketDataService* service,
                             const map<string, Bond>& _bonds, int port)
  : FileConnector<OrderBook<Bond>>(filename, service, port), bonds(_bonds) {}

void BondMarketDataFileConnector::ReadAndPublish() {
  ifstream file(filename);
  if (!file.is_open()) {
    cerr << "Error opening file: " << filename << endl;
    return;
  }
  
  string line;
  int lineCount = 0;
  int processedCount = 0;
  while (getline(file, line)) {
    lineCount++;
    if (line.empty()) continue;
    
    
    try {
      // Parse order book data
      // Format: productId date time bid1_price bid1_qty offer1_price offer1_qty ...
      istringstream iss(line);
      string productId, datePart, timePart;
      if (!(iss >> productId >> datePart >> timePart)) {
        cerr << "Warning: Failed to parse header on line " << lineCount << endl;
        continue;
      }
      string timestamp = datePart + " " + timePart;
      
      vector<Order> bidStack, offerStack;
      double price;
      long qty;
      
      // Read 5 levels of bid and offer
      for (int i = 0; i < 5; i++) {
        if (iss >> price >> qty) {
          bidStack.push_back(Order(price, qty, BID));
        }
      }
      for (int i = 0; i < 5; i++) {
        if (iss >> price >> qty) {
          offerStack.push_back(Order(price, qty, OFFER));
        }
      }
      
      // Find the bond
      Bond* bond = nullptr;
      for (auto& pair : bonds) {
        if (pair.second.GetProductId() == productId) {
          bond = &pair.second;
          break;
        }
      }
      
      if (bond != nullptr && !bidStack.empty() && !offerStack.empty()) {
        OrderBook<Bond> orderBook(*bond, bidStack, offerStack);
        service->OnMessage(orderBook);
        processedCount++;
        if (processedCount % 100000 == 0) {
          cout << "Processed " << processedCount << " market data updates..." << endl;
        }
      }
    } catch (const exception& e) {
      cerr << "Error on line " << lineCount << ": " << e.what() << endl;
      break;
    } catch (...) {
      cerr << "Unknown error on line " << lineCount << endl;
      break;
    }
  }
  cout << "Total market data processed: " << processedCount << " out of " << lineCount << " lines" << endl;
  
  file.close();
}

// BondMarketDataSocketConnector implementation
BondMarketDataSocketConnector::BondMarketDataSocketConnector(const string& host, int port, BondMarketDataService* service,
                                const map<string, Bond>& _bonds)
  : SocketSubscriberConnector<OrderBook<Bond>>(host, port, service), bonds(_bonds) {}

void BondMarketDataSocketConnector::ConnectAndSubscribe() {
  int sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd < 0) {
    cerr << "Error creating socket for market data" << endl;
    return;
  }
  
  struct sockaddr_in serv_addr;
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_port = htons(port);
  inet_pton(AF_INET, host.c_str(), &serv_addr.sin_addr);
  
  cout << "Connecting to market data publisher on " << host << ":" << port << "..." << endl;
  
  if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
    cerr << "Error connecting to market data publisher on " << host << ":" << port << endl;
    close(sockfd);
    return;
  }
  
  cout << "Connected! Receiving market data..." << endl;
  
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
        string productId, datePart, timePart;
        if (!(iss >> productId >> datePart >> timePart)) {
          continue;
        }
        
        vector<Order> bidStack, offerStack;
        double price;
        long qty;
        
        // Read 5 levels of bid and offer
        for (int i = 0; i < 5; i++) {
          if (iss >> price >> qty) {
            bidStack.push_back(Order(price, qty, BID));
          }
        }
        for (int i = 0; i < 5; i++) {
          if (iss >> price >> qty) {
            offerStack.push_back(Order(price, qty, OFFER));
          }
        }
        
        // Find the bond
        Bond* bond = nullptr;
        for (auto& pair : bonds) {
          if (pair.second.GetProductId() == productId) {
            bond = &pair.second;
            break;
          }
        }
        
        if (bond != nullptr && !bidStack.empty() && !offerStack.empty() && service != nullptr) {
          OrderBook<Bond> orderBook(*bond, bidStack, offerStack);
          service->OnMessage(orderBook);
          processedCount++;
          if (processedCount % 100000 == 0) {
            cout << "Processed " << processedCount << " market data updates..." << endl;
          }
        }
      } catch (const exception& e) {
        cerr << "Error parsing market data line: " << e.what() << endl;
      }
    }
  }
  
  cout << "Total market data processed: " << processedCount << endl;
  close(sockfd);
}

