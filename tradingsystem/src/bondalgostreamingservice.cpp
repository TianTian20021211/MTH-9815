/**
 * bondalgostreamingservice.cpp
 * Bond Algo Streaming Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondalgostreamingservice.hpp"
#include <iostream>

using namespace std;

// AlgoStream implementation
AlgoStream::AlgoStream() : priceStream(nullptr) {}

AlgoStream::AlgoStream(PriceStream<Bond>* _priceStream)
  : priceStream(_priceStream) {}

PriceStream<Bond>* AlgoStream::GetPriceStream() const {
  return priceStream;
}

// BondAlgoStreamingService implementation
BondAlgoStreamingService::BondAlgoStreamingService(BondStreamingService* _streamingService)
  : streamingService(_streamingService) {}

AlgoStream& BondAlgoStreamingService::GetData(const string& productId) {
  static AlgoStream dummy;
  auto it = algoStreams.find(productId);
  if (it != algoStreams.end()) {
    return it->second;
  }
  return dummy;
}

void BondAlgoStreamingService::SetStreamingService(BondStreamingService* _streamingService) {
  streamingService = _streamingService;
}

// BondAlgoStreamingServiceListener implementation
bool BondAlgoStreamingServiceListener::alternateSize = false;

BondAlgoStreamingServiceListener::BondAlgoStreamingServiceListener(BondAlgoStreamingService* _algoStreamingService,
                                    BondStreamingService* _streamingService)
  : streamingService(_streamingService) {}

void BondAlgoStreamingServiceListener::ProcessAdd(Price<Bond> &data) {
  try {
    if (streamingService == nullptr) return;
    
    const Bond& product = data.GetProduct();
    double mid = data.GetMid();
    double spread = data.GetBidOfferSpread();
    
    // Alternate visible sizes between 1000000 and 2000000
    alternateSize = !alternateSize;
    long visibleSize = alternateSize ? 1000000 : 2000000;
    long hiddenSize = visibleSize * 2; // Hidden size is twice visible size
    
    // Calculate bid and offer prices
    double bidPrice = mid - spread / 2.0;
    double offerPrice = mid + spread / 2.0;
    
    // Create price stream orders
    PriceStreamOrder bidOrder(bidPrice, visibleSize, hiddenSize, BID);
    PriceStreamOrder offerOrder(offerPrice, visibleSize, hiddenSize, OFFER);
    
    // Create price stream
    PriceStream<Bond> priceStream(product, bidOrder, offerOrder);
    
    // Send to StreamingService via PublishPrice
    streamingService->PublishPrice(priceStream);
  } catch (const exception& e) {
    cerr << "Error in BondAlgoStreamingServiceListener: " << e.what() << endl;
  } catch (...) {
    cerr << "Unknown error in BondAlgoStreamingServiceListener" << endl;
  }
}

void BondAlgoStreamingServiceListener::ProcessRemove(Price<Bond> &data) {}

void BondAlgoStreamingServiceListener::ProcessUpdate(Price<Bond> &data) {
  ProcessAdd(data);
}

