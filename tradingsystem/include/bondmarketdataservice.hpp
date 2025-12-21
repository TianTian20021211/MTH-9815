/**
 * bondmarketdataservice.hpp
 * Bond Market Data Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_MARKET_DATA_SERVICE_HPP
#define BOND_MARKET_DATA_SERVICE_HPP

#include "marketdataservice.hpp"
#include "bonds.hpp"
#include "connectors.hpp"
#include <map>
#include <vector>

using namespace std;

/**
 * Bond Market Data Service
 */
class BondMarketDataService : public MarketDataService<Bond> {
private:
  map<string, OrderBook<Bond>> orderBooks;
  vector<ServiceListener<OrderBook<Bond>>*> listeners;
  
public:
  // Get data on our service given a key
  virtual OrderBook<Bond>& GetData(string key) override;
  
  // The callback that a Connector should invoke for any new or updated data
  virtual void OnMessage(OrderBook<Bond> &data) override;
  
  // Add a listener to the Service
  virtual void AddListener(ServiceListener<OrderBook<Bond>> *listener) override;
  
  // Get all listeners on the Service
  virtual const vector<ServiceListener<OrderBook<Bond>>*>& GetListeners() const override;
  
  // Get the best bid/offer order
  virtual const BidOffer& GetBestBidOffer(const string &productId) override;
  
  // Aggregate the order book
  virtual const OrderBook<Bond>& AggregateDepth(const string &productId) override;
};

/**
 * File connector for reading market data from marketdata.txt
 */
class BondMarketDataFileConnector : public FileConnector<OrderBook<Bond>> {
private:
  map<string, Bond> bonds;
  
public:
  BondMarketDataFileConnector(const string& filename, BondMarketDataService* service,
                             const map<string, Bond>& _bonds, int port);
  
  void ReadAndPublish() override;
};

/**
 * Socket connector for receiving market data from file_publisher process
 */
class BondMarketDataSocketConnector : public SocketSubscriberConnector<OrderBook<Bond>> {
private:
  map<string, Bond> bonds;
  
public:
  BondMarketDataSocketConnector(const string& host, int port, BondMarketDataService* service,
                                const map<string, Bond>& _bonds);
  
  void ConnectAndSubscribe() override;
};

#endif
