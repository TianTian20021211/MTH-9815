/**
 * bondpositionservice.hpp
 * Bond Position Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_POSITION_SERVICE_HPP
#define BOND_POSITION_SERVICE_HPP

#include "positionservice.hpp"
#include "bonds.hpp"
#include <map>
#include <vector>

using namespace std;

/**
 * Bond Position Service
 * Maintains position state internally since Position template has private map
 */
class BondPositionService : public PositionService<Bond> {
private:
  // Internal position storage: productId -> (book -> quantity)
  map<string, map<string, long>> positionData;
  map<string, Bond> productMap;  // Store products by ID
  vector<ServiceListener<Position<Bond>>*> listeners;
  
public:
  // Get data on our service given a key
  virtual Position<Bond>& GetData(string key) override;
  
  // The callback that a Connector should invoke for any new or updated data
  virtual void OnMessage(Position<Bond> &data) override;
  
  // Add a listener to the Service
  virtual void AddListener(ServiceListener<Position<Bond>> *listener) override;
  
  // Get all listeners on the Service
  virtual const vector<ServiceListener<Position<Bond>>*>& GetListeners() const override;
  
  // Add a trade to the service
  virtual void AddTrade(const Trade<Bond> &trade) override;
  
  // Helper to get position for a book
  long GetPosition(const string& productId, const string& book);
  
  // Helper to get aggregate position
  long GetAggregatePosition(const string& productId);
};

/**
 * Listener from TradeBookingService to PositionService
 */
class BondPositionServiceListener : public ServiceListener<Trade<Bond>> {
private:
  BondPositionService* positionService;
  
public:
  BondPositionServiceListener(BondPositionService* _positionService);
  
  virtual void ProcessAdd(Trade<Bond> &data) override;
  virtual void ProcessRemove(Trade<Bond> &data) override;
  virtual void ProcessUpdate(Trade<Bond> &data) override;
};

#endif
