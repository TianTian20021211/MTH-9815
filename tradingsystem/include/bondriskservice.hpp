/**
 * bondriskservice.hpp
 * Bond Risk Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_RISK_SERVICE_HPP
#define BOND_RISK_SERVICE_HPP

#include "soa.hpp"
#include "riskservice.hpp"
#include "bonds.hpp"
#include "bondpositionservice.hpp"
#include <map>
#include <vector>
#include <string>

using namespace std;

/**
 * Bond Risk Service
 * Note: Base class has methods with = 0 but not marked virtual, so we work around this
 */
class BondRiskService : public Service<string, PV01<Bond>> {
private:
  map<string, PV01<Bond>> risks;
  map<string, PV01<BucketedSector<Bond>>> bucketedRisks;
  vector<ServiceListener<PV01<Bond>>*> listeners;
  BondPositionService* positionService;  // Need access to get aggregate positions
  
  string GetTenorFromProductId(const string& productId);
  void UpdateBucketedRisks(const Position<Bond>& position);
  
public:
  // Get all bucketed risks (for historical data service)
  const map<string, PV01<BucketedSector<Bond>>>& GetBucketedRisks() const;
  
  // Get data on our service given a key
  virtual PV01<Bond>& GetData(string key) override;
  
  // The callback that a Connector should invoke for any new or updated data
  virtual void OnMessage(PV01<Bond> &data) override;
  
  // Add a listener to the Service
  virtual void AddListener(ServiceListener<PV01<Bond>> *listener) override;
  
  // Get all listeners on the Service
  virtual const vector<ServiceListener<PV01<Bond>>*>& GetListeners() const override;
  
  // Add a position that the service will risk
  void AddPosition(Position<Bond> &position);
  
  // Helper method to add position with quantity
  void AddPositionWithQuantity(const Bond& product, long quantity);
  
  // Set position service (needed for bucketed risk calculation)
  void SetPositionService(BondPositionService* _positionService);
  
  // Get the bucketed risk for the bucket sector
  const PV01<BucketedSector<Bond>>& GetBucketedRisk(const BucketedSector<Bond> &sector) const;
};

/**
 * Listener from PositionService to RiskService
 */
class BondRiskServiceListener : public ServiceListener<Position<Bond>> {
private:
  BondRiskService* riskService;
  BondPositionService* positionService;  // Need access to get quantities
  
public:
  BondRiskServiceListener(BondRiskService* _riskService, BondPositionService* _positionService);
  
  virtual void ProcessAdd(Position<Bond> &data) override;
  virtual void ProcessRemove(Position<Bond> &data) override;
  virtual void ProcessUpdate(Position<Bond> &data) override;
};

#endif
