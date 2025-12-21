/**
 * guiservice.cpp
 * GUI Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "guiservice.hpp"
#include "bonds.hpp"
#include "connectors.hpp"
#include "boost/date_time/gregorian/gregorian.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <chrono>

using namespace std;
using namespace boost::gregorian;

// GUIService implementation
GUIService::GUIService(const string& outputFilename) 
  : outputFile(outputFilename), updateCount(0) {
  lastUpdateTime = chrono::steady_clock::now();
}

GUIService::~GUIService() {
  // Clean up allocated Price objects
  for (auto& pair : prices) {
    if (pair.second != nullptr) {
      delete pair.second;
    }
  }
  if (outputFile.is_open()) {
    outputFile.close();
  }
}

Price<Bond>& GUIService::GetData(const string& productId) {
  static Bond dummyBond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1));
  static Price<Bond> dummy(dummyBond, 0.0, 0.0);
  auto it = prices.find(productId);
  if (it != prices.end() && it->second != nullptr) {
    return *it->second;
  }
  return dummy;
}

void GUIService::OnPriceUpdate(Price<Bond>& price) {
  // Check throttle
  auto now = chrono::steady_clock::now();
  auto elapsed = chrono::duration_cast<chrono::milliseconds>(
    now - lastUpdateTime).count();
  
  if (elapsed >= THROTTLE_MS && updateCount < MAX_UPDATES) {
    string productId = price.GetProduct().GetProductId();
    // Create new Price object (can't copy-assign due to reference member)
    auto it = prices.find(productId);
    if (it != prices.end()) {
      if (it->second != nullptr) {
        delete it->second;
      }
      it->second = new Price<Bond>(price.GetProduct(), price.GetMid(), price.GetBidOfferSpread());
    } else {
      prices.insert(make_pair(productId, new Price<Bond>(price.GetProduct(), price.GetMid(), price.GetBidOfferSpread())));
    }
    
    // Write to file with timestamp and fractional notation
    if (outputFile.is_open()) {
      string fractionalMid = PriceUtils::DecimalToFractional(price.GetMid());
      string fractionalSpread = PriceUtils::DecimalToFractional(price.GetBidOfferSpread());
      
      outputFile << GetTimestamp() << ","
                 << productId << ","
                 << fractionalMid << ","
                 << fractionalSpread << endl;
    }
    
    updateCount++;
    lastUpdateTime = now;
  }
}

// GUIServiceListener implementation
GUIServiceListener::GUIServiceListener(GUIService* _guiService)
  : guiService(_guiService) {
  lastUpdateTime = chrono::steady_clock::now();
}

void GUIServiceListener::ProcessAdd(Price<Bond> &data) {
  try {
    if (guiService == nullptr) return;
    
    auto now = chrono::steady_clock::now();
    auto elapsed = chrono::duration_cast<chrono::milliseconds>(
      now - lastUpdateTime).count();
    
    if (elapsed >= THROTTLE_MS) {
      guiService->OnPriceUpdate(data);
      lastUpdateTime = now;
    }
  } catch (const exception& e) {
    cerr << "Error in GUIServiceListener: " << e.what() << endl;
  } catch (...) {
    cerr << "Unknown error in GUIServiceListener" << endl;
  }
}

void GUIServiceListener::ProcessRemove(Price<Bond> &data) {}

void GUIServiceListener::ProcessUpdate(Price<Bond> &data) {
  ProcessAdd(data);
}

