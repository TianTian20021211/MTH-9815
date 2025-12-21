/**
 * bondtradebookingservice.hpp
 * Bond Trade Booking Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_TRADE_BOOKING_SERVICE_HPP
#define BOND_TRADE_BOOKING_SERVICE_HPP

#include "soa.hpp"
#include "tradebookingservice.hpp"
#include "bonds.hpp"
#include "connectors.hpp"
#include <map>
#include <vector>

using namespace std;

/**
 * Bond Trade Booking Service
 * Note: Base class has methods with = 0 but not marked virtual, so we work around this
 */
class BondTradeBookingService : public Service<string, Trade<Bond>> {
private:
  map<string, Trade<Bond>> trades;
  vector<ServiceListener<Trade<Bond>>*> listeners;
  
public:
  // Get data on our service given a key
  virtual Trade<Bond>& GetData(string key) override;
  
  // The callback that a Connector should invoke for any new or updated data
  virtual void OnMessage(Trade<Bond> &data) override;
  
  // Add a listener to the Service
  virtual void AddListener(ServiceListener<Trade<Bond>> *listener) override;
  
  // Get all listeners on the Service
  virtual const vector<ServiceListener<Trade<Bond>>*>& GetListeners() const override;
  
  // Book the trade
  void BookTrade(const Trade<Bond> &trade);
};

/**
 * File connector for reading trades from trades.txt
 */
class BondTradeBookingFileConnector : public FileConnector<Trade<Bond>> {
private:
  map<string, Bond> bonds;
  
public:
  BondTradeBookingFileConnector(const string& filename, BondTradeBookingService* service,
                               const map<string, Bond>& _bonds, int port);
  
  void ReadAndPublish() override;
};

/**
 * Socket connector for receiving trades from file_publisher process
 */
class BondTradeBookingSocketConnector : public SocketSubscriberConnector<Trade<Bond>> {
private:
  map<string, Bond> bonds;
  
public:
  BondTradeBookingSocketConnector(const string& host, int port, BondTradeBookingService* service,
                                  const map<string, Bond>& _bonds);
  
  void ConnectAndSubscribe() override;
};

#endif
