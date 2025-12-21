/**
 * bondalgostreamingservice.hpp
 * Bond Algo Streaming Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_ALGO_STREAMING_SERVICE_HPP
#define BOND_ALGO_STREAMING_SERVICE_HPP

#include "pricingservice.hpp"
#include "streamingservice.hpp"
#include "bonds.hpp"
#include "bondstreamingservice.hpp"
#include <map>
#include <string>
#include <vector>

using namespace std;

/**
 * AlgoStream object
 */
class AlgoStream {
private:
  PriceStream<Bond>* priceStream;
  
public:
  AlgoStream();
  AlgoStream(PriceStream<Bond>* _priceStream);
  
  PriceStream<Bond>* GetPriceStream() const;
};

/**
 * Bond Algo Streaming Service
 * Keyed on product identifier with value an AlgoStream object
 */
class BondAlgoStreamingService {
private:
  map<string, AlgoStream> algoStreams;
  BondStreamingService* streamingService;
  
public:
  BondAlgoStreamingService(BondStreamingService* _streamingService);
  
  AlgoStream& GetData(const string& productId);
  
  void SetStreamingService(BondStreamingService* _streamingService);
};

/**
 * Listener from PricingService to AlgoStreamingService
 */
class BondAlgoStreamingServiceListener : public ServiceListener<Price<Bond>> {
private:
  BondStreamingService* streamingService;
  static bool alternateSize;
  
public:
  BondAlgoStreamingServiceListener(BondAlgoStreamingService* _algoStreamingService,
                                    BondStreamingService* _streamingService);
  
  virtual void ProcessAdd(Price<Bond> &data) override;
  virtual void ProcessRemove(Price<Bond> &data) override;
  virtual void ProcessUpdate(Price<Bond> &data) override;
};

#endif
