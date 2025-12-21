/**
 * bondstreamingservice.hpp
 * Bond Streaming Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_STREAMING_SERVICE_HPP
#define BOND_STREAMING_SERVICE_HPP

#include "soa.hpp"
#include "streamingservice.hpp"
#include "bonds.hpp"
#include "connectors.hpp"
#include <map>
#include <vector>

using namespace std;

/**
 * Bond Streaming Service
 * Note: Base class has methods with = 0 but not marked virtual, so we work around this
 */
class BondStreamingService : public Service<string, PriceStream<Bond>> {
private:
  map<string, PriceStream<Bond>> streams;
  vector<ServiceListener<PriceStream<Bond>>*> listeners;
  Connector<PriceStream<Bond>>* connector;
  
public:
  BondStreamingService();
  
  // Get data on our service given a key
  virtual PriceStream<Bond>& GetData(string key) override;
  
  // The callback that a Connector should invoke for any new or updated data
  virtual void OnMessage(PriceStream<Bond> &data) override;
  
  // Add a listener to the Service
  virtual void AddListener(ServiceListener<PriceStream<Bond>> *listener) override;
  
  // Get all listeners on the Service
  virtual const vector<ServiceListener<PriceStream<Bond>>*>& GetListeners() const override;
  
  // Publish two-way prices
  void PublishPrice(const PriceStream<Bond>& priceStream);
  
  void SetConnector(Connector<PriceStream<Bond>>* _connector);
};

#endif
