/**
 * bondalgoexecutionservice.hpp
 * Bond Algo Execution Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_ALGO_EXECUTION_SERVICE_HPP
#define BOND_ALGO_EXECUTION_SERVICE_HPP

#include "marketdataservice.hpp"
#include "executionservice.hpp"
#include "bonds.hpp"
#include "bondexecutionservice.hpp"
#include "bondmarketdataservice.hpp"
#include <map>
#include <string>
#include <vector>

using namespace std;

/**
 * AlgoExecution object
 */
class AlgoExecution {
private:
  ExecutionOrder<Bond>* executionOrder;
  
public:
  AlgoExecution();
  AlgoExecution(ExecutionOrder<Bond>* _executionOrder);
  
  ExecutionOrder<Bond>* GetExecutionOrder() const;
};

/**
 * Bond Algo Execution Service
 * Keyed on product identifier with value an AlgoExecution object
 */
class BondAlgoExecutionService {
private:
  map<string, AlgoExecution> algoExecutions;
  BondExecutionService* executionService;
  
public:
  BondAlgoExecutionService(BondExecutionService* _executionService);
  
  AlgoExecution& GetData(const string& productId);
  
  void SetExecutionService(BondExecutionService* _executionService);
};

/**
 * Listener from MarketDataService to AlgoExecutionService
 */
class BondAlgoExecutionServiceListener : public ServiceListener<OrderBook<Bond>> {
private:
  BondMarketDataService* marketDataService;
  BondExecutionService* executionService;
  int orderIdCounter;
  static bool alternateSide;
  
public:
  BondAlgoExecutionServiceListener(BondAlgoExecutionService* _algoExecutionService,
                                   BondMarketDataService* _marketDataService,
                                   BondExecutionService* _executionService);
  
  virtual void ProcessAdd(OrderBook<Bond> &data) override;
  virtual void ProcessRemove(OrderBook<Bond> &data) override;
  virtual void ProcessUpdate(OrderBook<Bond> &data) override;
};

#endif
