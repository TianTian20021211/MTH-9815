/**
 * bondinquiryservice.cpp
 * Bond Inquiry Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondinquiryservice.hpp"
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

// BondInquiryService implementation
Inquiry<Bond>& BondInquiryService::GetData(string key) {
  static Inquiry<Bond> dummy("", Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)), BUY, 0, 0.0, RECEIVED);
  auto it = inquiries.find(key);
  if (it != inquiries.end()) {
    return it->second;
  }
  return dummy;
}

void BondInquiryService::OnMessage(Inquiry<Bond> &data) {
  string inquiryId = data.GetInquiryId();
  auto it = inquiries.find(inquiryId);
  if (it != inquiries.end()) {
    it->second = data;
  } else {
    inquiries.insert(make_pair(inquiryId, data));
  }
  
  // If state is RECEIVED, send quote
  if (data.GetState() == RECEIVED) {
    SendQuote(inquiryId, 100.0);
  }
  // If state is QUOTED, send DONE
  else if (data.GetState() == QUOTED) {
    // Update to DONE state
    Inquiry<Bond> doneInquiry(
      inquiryId,
      data.GetProduct(),
      data.GetSide(),
      data.GetQuantity(),
      data.GetPrice(),
      DONE
    );
    auto it2 = inquiries.find(inquiryId);
    if (it2 != inquiries.end()) {
      it2->second = doneInquiry;
    } else {
      inquiries.insert(make_pair(inquiryId, doneInquiry));
    }
    
    // Notify listeners
    for (auto listener : listeners) {
      listener->ProcessUpdate(doneInquiry);
    }
  }
}

void BondInquiryService::AddListener(ServiceListener<Inquiry<Bond>> *listener) {
  listeners.push_back(listener);
}

const vector<ServiceListener<Inquiry<Bond>>*>& BondInquiryService::GetListeners() const {
  return listeners;
}

void BondInquiryService::SendQuote(const string &inquiryId, double price) {
  auto it = inquiries.find(inquiryId);
  if (it != inquiries.end()) {
    Inquiry<Bond> inquiry = it->second;
    
    // Create quoted inquiry
    Inquiry<Bond> quotedInquiry(
      inquiryId,
      inquiry.GetProduct(),
      inquiry.GetSide(),
      inquiry.GetQuantity(),
      price,
      QUOTED
    );
    
    // Send via connector (which will transition to QUOTED and send back)
    if (connector) {
      connector->Publish(quotedInquiry);
    }
  }
}

void BondInquiryService::RejectInquiry(const string &inquiryId) {
  auto it = inquiries.find(inquiryId);
  if (it != inquiries.end()) {
    Inquiry<Bond> inquiry = it->second;
    Inquiry<Bond> rejectedInquiry(
      inquiryId,
      inquiry.GetProduct(),
      inquiry.GetSide(),
      inquiry.GetQuantity(),
      inquiry.GetPrice(),
      REJECTED
    );
    auto it3 = inquiries.find(inquiryId);
    if (it3 != inquiries.end()) {
      it3->second = rejectedInquiry;
    } else {
      inquiries.insert(make_pair(inquiryId, rejectedInquiry));
    }
    
    // Notify listeners
    for (auto listener : listeners) {
      listener->ProcessUpdate(rejectedInquiry);
    }
  }
}

void BondInquiryService::SetConnector(Connector<Inquiry<Bond>>* _connector) {
  connector = _connector;
}

// BondInquiryFileConnector implementation
BondInquiryFileConnector::BondInquiryFileConnector(const string& filename, BondInquiryService* service,
                          const map<string, Bond>& _bonds, int port)
  : FileConnector<Inquiry<Bond>>(filename, service, port), bonds(_bonds) {}

void BondInquiryFileConnector::ReadAndPublish() {
  ifstream file(filename);
  if (!file.is_open()) {
    cerr << "Error opening file: " << filename << endl;
    return;
  }
  
  string line;
  while (getline(file, line)) {
    if (line.empty()) continue;
    
    // Format: inquiryId productId date time side quantity price state
    istringstream iss(line);
    string inquiryId, productId, datePart, timePart, sideStr, stateStr;
    long quantity;
    double price;
    
    if (iss >> inquiryId >> productId >> datePart >> timePart >> sideStr >> quantity >> price >> stateStr) {
      string timestamp = datePart + " " + timePart;
      Side side = (sideStr == "BUY") ? BUY : SELL;
      InquiryState state = (stateStr == "RECEIVED") ? RECEIVED : DONE;
      
      // Find the bond
      Bond* bond = nullptr;
      for (auto& pair : bonds) {
        if (pair.second.GetProductId() == productId) {
          bond = &pair.second;
          break;
        }
      }
      
      if (bond) {
        Inquiry<Bond> inquiry(inquiryId, *bond, side, quantity, price, state);
        service->OnMessage(inquiry);
      }
    }
  }
  
  file.close();
}

// BondInquiryConnector implementation
BondInquiryConnector::BondInquiryConnector(BondInquiryService* _inquiryService)
  : inquiryService(_inquiryService) {}

void BondInquiryConnector::Publish(Inquiry<Bond> &data) {
  // When inquiry is RECEIVED, send quote of 100 and transition to QUOTED
  if (data.GetState() == RECEIVED) {
    // Send quote of 100
    double quotePrice = 100.0;
    Inquiry<Bond> quotedInquiry(
      data.GetInquiryId(),
      data.GetProduct(),
      data.GetSide(),
      data.GetQuantity(),
      quotePrice,
      QUOTED
    );
    inquiryService->OnMessage(quotedInquiry);
    
    // Immediately transition to DONE
    Inquiry<Bond> doneInquiry(
      data.GetInquiryId(),
      data.GetProduct(),
      data.GetSide(),
      data.GetQuantity(),
      quotePrice,
      DONE
    );
    inquiryService->OnMessage(doneInquiry);
  }
}

// BondInquirySocketConnector implementation
BondInquirySocketConnector::BondInquirySocketConnector(const string& host, int port, BondInquiryService* service,
                             const map<string, Bond>& _bonds)
  : SocketSubscriberConnector<Inquiry<Bond>>(host, port, service), bonds(_bonds) {}

void BondInquirySocketConnector::ConnectAndSubscribe() {
  int sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd < 0) {
    cerr << "Error creating socket for inquiries" << endl;
    return;
  }
  
  struct sockaddr_in serv_addr;
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_port = htons(port);
  inet_pton(AF_INET, host.c_str(), &serv_addr.sin_addr);
  
  cout << "Connecting to inquiry publisher on " << host << ":" << port << "..." << endl;
  
  if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
    cerr << "Error connecting to inquiry publisher on " << host << ":" << port << endl;
    close(sockfd);
    return;
  }
  
  cout << "Connected! Receiving inquiries..." << endl;
  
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
        string inquiryId, productId, datePart, timePart, sideStr, stateStr;
        long quantity;
        double price;
        
        // Format: inquiryId productId date time side quantity price state
        if (iss >> inquiryId >> productId >> datePart >> timePart >> sideStr >> quantity >> price >> stateStr) {
          Side side = (sideStr == "BUY") ? BUY : SELL;
          InquiryState state = (stateStr == "RECEIVED") ? RECEIVED : DONE;
          
          // Find the bond
          Bond* bond = nullptr;
          for (auto& pair : bonds) {
            if (pair.second.GetProductId() == productId) {
              bond = &pair.second;
              break;
            }
          }
          
          if (bond != nullptr && service != nullptr) {
            Inquiry<Bond> inquiry(inquiryId, *bond, side, quantity, price, state);
            service->OnMessage(inquiry);
            processedCount++;
          }
        }
      } catch (const exception& e) {
        cerr << "Error parsing inquiry line: " << e.what() << endl;
      }
    }
  }
  
  cout << "Total inquiries processed: " << processedCount << endl;
  close(sockfd);
}

