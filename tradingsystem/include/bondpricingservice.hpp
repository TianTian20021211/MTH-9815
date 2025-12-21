/**
 * bondpricingservice.hpp
 * Bond Pricing Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_PRICING_SERVICE_HPP
#define BOND_PRICING_SERVICE_HPP

#include "pricingservice.hpp"
#include "bonds.hpp"
#include "connectors.hpp"
#include <map>
#include <vector>

using namespace std;

/**
 * Bond Pricing Service
 */
class BondPricingService : public PricingService<Bond> {
private:
  map<string, Price<Bond>*> prices;  // Store pointers since Price has reference member
  vector<ServiceListener<Price<Bond>>*> listeners;
  
public:
  ~BondPricingService();
  
  // Get data on our service given a key
  virtual Price<Bond>& GetData(string key) override;
  
  // The callback that a Connector should invoke for any new or updated data
  virtual void OnMessage(Price<Bond> &data) override;
  
  // Add a listener to the Service
  virtual void AddListener(ServiceListener<Price<Bond>> *listener) override;
  
  // Get all listeners on the Service
  virtual const vector<ServiceListener<Price<Bond>>*>& GetListeners() const override;
};

/**
 * File connector for reading prices from prices.txt
 */
class BondPricingFileConnector : public FileConnector<Price<Bond>> {
private:
  map<string, Bond> bonds;
  
public:
  BondPricingFileConnector(const string& filename, BondPricingService* service, 
                          const map<string, Bond>& _bonds, int port);
  
  void ReadAndPublish() override;
};

/**
 * Socket connector for receiving prices from file_publisher process
 */
class BondPricingSocketConnector : public SocketSubscriberConnector<Price<Bond>> {
private:
  map<string, Bond> bonds;
  
public:
  BondPricingSocketConnector(const string& host, int port, BondPricingService* service,
                             const map<string, Bond>& _bonds);
  
  void ConnectAndSubscribe() override;
};

#endif
