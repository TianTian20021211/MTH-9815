/**
 * bondpricingservice.cpp
 * Bond Pricing Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondpricingservice.hpp"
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

// BondPricingService implementation
BondPricingService::~BondPricingService() {
  // Clean up allocated Price objects
  for (auto& pair : prices) {
    if (pair.second != nullptr) {
      delete pair.second;
    }
  }
}

Price<Bond>& BondPricingService::GetData(string key) {
  static Bond dummyBond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1));
  static Price<Bond> dummy(dummyBond, 0.0, 0.0);
  auto it = prices.find(key);
  if (it != prices.end() && it->second != nullptr) {
    return *it->second;
  }
  return dummy;
}

void BondPricingService::OnMessage(Price<Bond> &data) {
  try {
    string productId = data.GetProduct().GetProductId();
    
    // Create new Price object (can't copy-assign due to reference member)
    auto it = prices.find(productId);
    Price<Bond>* newPrice = new Price<Bond>(data.GetProduct(), data.GetMid(), data.GetBidOfferSpread());
    
    if (it != prices.end()) {
      // Delete old price if exists
      if (it->second != nullptr) {
        delete it->second;
      }
      it->second = newPrice;
    } else {
      prices.insert(make_pair(productId, newPrice));
    }
    
    // Notify all listeners
    for (auto listener : listeners) {
      if (listener != nullptr) {
        listener->ProcessAdd(data);
      }
    }
  } catch (const exception& e) {
    cerr << "Error in OnMessage: " << e.what() << endl;
  } catch (...) {
    cerr << "Unknown error in OnMessage" << endl;
  }
}

void BondPricingService::AddListener(ServiceListener<Price<Bond>> *listener) {
  listeners.push_back(listener);
}

const vector<ServiceListener<Price<Bond>>*>& BondPricingService::GetListeners() const {
  return listeners;
}

// BondPricingFileConnector implementation
BondPricingFileConnector::BondPricingFileConnector(const string& filename, BondPricingService* service, 
                          const map<string, Bond>& _bonds, int port)
  : FileConnector<Price<Bond>>(filename, service, port), bonds(_bonds) {}

void BondPricingFileConnector::ReadAndPublish() {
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
      istringstream iss(line);
      string productId, datePart, timePart;
      double mid, spread;
      
      // Format: productId date time mid spread
      if (iss >> productId >> datePart >> timePart >> mid >> spread) {
        string timestamp = datePart + " " + timePart;
        // Find the bond by CUSIP
        Bond* bond = nullptr;
        for (auto& pair : bonds) {
          if (pair.second.GetProductId() == productId) {
            bond = &pair.second;
            break;
          }
        }
        
        if (bond != nullptr) {
          Price<Bond> price(*bond, mid, spread);
          service->OnMessage(price);
          processedCount++;
          if (processedCount % 100000 == 0) {
            cout << "Processed " << processedCount << " prices..." << endl;
          }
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
  cout << "Total prices processed: " << processedCount << " out of " << lineCount << " lines" << endl;
  
  file.close();
}

// BondPricingSocketConnector implementation
BondPricingSocketConnector::BondPricingSocketConnector(const string& host, int port, BondPricingService* service,
                             const map<string, Bond>& _bonds)
  : SocketSubscriberConnector<Price<Bond>>(host, port, service), bonds(_bonds) {}

void BondPricingSocketConnector::ConnectAndSubscribe() {
  int sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd < 0) {
    cerr << "Error creating socket for pricing" << endl;
    return;
  }
  
  struct sockaddr_in serv_addr;
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_port = htons(port);
  inet_pton(AF_INET, host.c_str(), &serv_addr.sin_addr);
  
  cout << "Connecting to pricing publisher on " << host << ":" << port << "..." << endl;
  
  if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
    cerr << "Error connecting to pricing publisher on " << host << ":" << port << endl;
    close(sockfd);
    return;
  }
  
  cout << "Connected! Receiving prices..." << endl;
  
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
        double mid, spread;
        
        // Format: productId date time mid spread
        if (iss >> productId >> datePart >> timePart >> mid >> spread) {
          // Find the bond by CUSIP
          Bond* bond = nullptr;
          for (auto& pair : bonds) {
            if (pair.second.GetProductId() == productId) {
              bond = &pair.second;
              break;
            }
          }
          
          if (bond != nullptr && service != nullptr) {
            Price<Bond> price(*bond, mid, spread);
            service->OnMessage(price);
            processedCount++;
            if (processedCount % 100000 == 0) {
              cout << "Processed " << processedCount << " prices..." << endl;
            }
          }
        }
      } catch (const exception& e) {
        cerr << "Error parsing price line: " << e.what() << endl;
      }
    }
  }
  
  cout << "Total prices processed: " << processedCount << endl;
  close(sockfd);
}

