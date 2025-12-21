/**
 * bondstreamingservice.cpp
 * Bond Streaming Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondstreamingservice.hpp"
#include <iostream>
#include "boost/date_time/gregorian/gregorian.hpp"

using namespace std;
using namespace boost::gregorian;

// BondStreamingService implementation
BondStreamingService::BondStreamingService() : connector(nullptr) {}

PriceStream<Bond>& BondStreamingService::GetData(string key) {
  static PriceStream<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)),
                               PriceStreamOrder(0.0, 0, 0, BID),
                               PriceStreamOrder(0.0, 0, 0, OFFER));
  auto it = streams.find(key);
  if (it != streams.end()) {
    return it->second;
  }
  return dummy;
}

void BondStreamingService::OnMessage(PriceStream<Bond> &data) {
  string productId = data.GetProduct().GetProductId();
  auto it = streams.find(productId);
  if (it != streams.end()) {
    it->second = data;
  } else {
    streams.insert(make_pair(productId, data));
  }
  
  // Publish the price stream
  PublishPrice(data);
}

void BondStreamingService::AddListener(ServiceListener<PriceStream<Bond>> *listener) {
  listeners.push_back(listener);
}

const vector<ServiceListener<PriceStream<Bond>>*>& BondStreamingService::GetListeners() const {
  return listeners;
}

void BondStreamingService::PublishPrice(const PriceStream<Bond>& priceStream) {
  try {
    // Notify all listeners
    for (auto listener : listeners) {
      if (listener != nullptr) {
        PriceStream<Bond> nonConstStream = priceStream;
        listener->ProcessAdd(nonConstStream);
      }
    }
    
    // Publish via connector
    if (connector) {
      PriceStream<Bond> nonConstStream = priceStream;
      connector->Publish(nonConstStream);
    }
  } catch (const exception& e) {
    cerr << "Error in PublishPrice: " << e.what() << endl;
  } catch (...) {
    cerr << "Unknown error in PublishPrice" << endl;
  }
}

void BondStreamingService::SetConnector(Connector<PriceStream<Bond>>* _connector) {
  connector = _connector;
}

