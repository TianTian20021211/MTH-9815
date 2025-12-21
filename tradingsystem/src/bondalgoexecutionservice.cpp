/**
 * bondalgoexecutionservice.cpp
 * Bond Algo Execution Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondalgoexecutionservice.hpp"
#include <cmath>
#include <iostream>

using namespace std;

// AlgoExecution implementation
AlgoExecution::AlgoExecution() : executionOrder(nullptr) {}

AlgoExecution::AlgoExecution(ExecutionOrder<Bond>* _executionOrder)
  : executionOrder(_executionOrder) {}

ExecutionOrder<Bond>* AlgoExecution::GetExecutionOrder() const {
  return executionOrder;
}

// BondAlgoExecutionService implementation
BondAlgoExecutionService::BondAlgoExecutionService(BondExecutionService* _executionService)
  : executionService(_executionService) {}

AlgoExecution& BondAlgoExecutionService::GetData(const string& productId) {
  static AlgoExecution dummy;
  auto it = algoExecutions.find(productId);
  if (it != algoExecutions.end()) {
    return it->second;
  }
  return dummy;
}

void BondAlgoExecutionService::SetExecutionService(BondExecutionService* _executionService) {
  executionService = _executionService;
}

// BondAlgoExecutionServiceListener implementation
bool BondAlgoExecutionServiceListener::alternateSide = false;

BondAlgoExecutionServiceListener::BondAlgoExecutionServiceListener(BondAlgoExecutionService* _algoExecutionService,
                                   BondMarketDataService* _marketDataService,
                                   BondExecutionService* _executionService)
  : marketDataService(_marketDataService),
    executionService(_executionService),
    orderIdCounter(1) {}

void BondAlgoExecutionServiceListener::ProcessAdd(OrderBook<Bond> &data) {
  string productId = data.GetProduct().GetProductId();
  
  // Get best bid/offer
  const BidOffer& bestBidOffer = marketDataService->GetBestBidOffer(productId);
  const Order& bidOrder = bestBidOffer.GetBidOrder();
  const Order& offerOrder = bestBidOffer.GetOfferOrder();
  
  // Check if spread is at tightest (1/128th = 0.0078125)
  double spread = offerOrder.GetPrice() - bidOrder.GetPrice();
  double tightestSpread = 1.0 / 128.0;
  
  if (fabs(spread - tightestSpread) < 0.0001) {
    // Alternate between bid and offer
    alternateSide = !alternateSide;
    
    PricingSide side;
    long quantity;
    double price;
    
    if (alternateSide) {
      // Aggress the offer (take the offer side, so we BUY)
      side = OFFER;
      quantity = offerOrder.GetQuantity();
      price = offerOrder.GetPrice();
    } else {
      // Aggress the bid (take the bid side, so we SELL)
      side = BID;
      quantity = bidOrder.GetQuantity();
      price = bidOrder.GetPrice();
    }
    
    // Create execution order
    string orderId = "ORDER" + to_string(orderIdCounter++);
    ExecutionOrder<Bond> executionOrder(
      data.GetProduct(),
      side,
      orderId,
      MARKET,
      price,
      quantity,
      0,  // hidden quantity
      "",
      false
    );
    
    // Send to ExecutionService
    if (executionService) {
      // Set the side before sending
      executionService->SetOrderSide(orderId, side);
      executionService->OnMessage(executionOrder);
    }
  }
}

void BondAlgoExecutionServiceListener::ProcessRemove(OrderBook<Bond> &data) {}

void BondAlgoExecutionServiceListener::ProcessUpdate(OrderBook<Bond> &data) {
  ProcessAdd(data);
}

