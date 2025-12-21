/**
 * bondexecutionservice.hpp
 * Bond Execution Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_EXECUTION_SERVICE_HPP
#define BOND_EXECUTION_SERVICE_HPP

#include "soa.hpp"
#include "executionservice.hpp"
#include "tradebookingservice.hpp"
#include "bonds.hpp"
#include "connectors.hpp"
#include "bondtradebookingservice.hpp"
#include <map>
#include <vector>
#include <string>

using namespace std;

/**
 * Bond Execution Service
 * Note: Base class has methods with = 0 but not marked virtual, so we work around this
 */
class BondExecutionService : public Service<string, ExecutionOrder<Bond>> {
private:
  map<string, ExecutionOrder<Bond>> orders;
  map<string, PricingSide> orderSides;  // Track side for each order
  vector<ServiceListener<ExecutionOrder<Bond>>*> listeners;
  Connector<ExecutionOrder<Bond>>* connector;
  BondTradeBookingService* tradeBookingService;
  int bookCounter; // Cycle through books
  
public:
  BondExecutionService(BondTradeBookingService* _tradeBookingService);
  
  // Get data on our service given a key
  virtual ExecutionOrder<Bond>& GetData(string key) override;
  
  // The callback that a Connector should invoke for any new or updated data
  virtual void OnMessage(ExecutionOrder<Bond> &data) override;
  
  // Add a listener to the Service
  virtual void AddListener(ServiceListener<ExecutionOrder<Bond>> *listener) override;
  
  // Get all listeners on the Service
  virtual const vector<ServiceListener<ExecutionOrder<Bond>>*>& GetListeners() const override;
  
  // Helper to set order side (called before OnMessage)
  void SetOrderSide(const string& orderId, PricingSide side);
  
  // Execute an order on a market
  void ExecuteOrder(const ExecutionOrder<Bond>& order, Market market);
  
  void SetConnector(Connector<ExecutionOrder<Bond>>* _connector);
  
  Connector<ExecutionOrder<Bond>>* GetConnector();
};

/**
 * Listener from AlgoExecutionService to ExecutionService
 */
class BondExecutionServiceListener : public ServiceListener<ExecutionOrder<Bond>> {
private:
  BondExecutionService* executionService;
  
public:
  BondExecutionServiceListener(BondExecutionService* _executionService);
  
  virtual void ProcessAdd(ExecutionOrder<Bond> &data) override;
  virtual void ProcessRemove(ExecutionOrder<Bond> &data) override;
  virtual void ProcessUpdate(ExecutionOrder<Bond> &data) override;
};

#endif
