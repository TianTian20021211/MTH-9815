/**
 * guiservice.hpp
 * GUI Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef GUI_SERVICE_HPP
#define GUI_SERVICE_HPP

#include "pricingservice.hpp"
#include "bonds.hpp"
#include "connectors.hpp"
#include <map>
#include <vector>
#include <fstream>
#include <chrono>
#include <string>

using namespace std;

/**
 * GUI Service
 * Keyed on product identifier with value a Price object
 */
class GUIService {
private:
  map<string, Price<Bond>*> prices;  // Store pointers since Price has reference member
  ofstream outputFile;
  int updateCount;
  static const int MAX_UPDATES = 100;
  static const int THROTTLE_MS = 300;
  chrono::steady_clock::time_point lastUpdateTime;
  
public:
  GUIService(const string& outputFilename);
  ~GUIService();
  
  Price<Bond>& GetData(const string& productId);
  
  void OnPriceUpdate(Price<Bond>& price);
};

/**
 * Throttled listener from PricingService to GUIService
 */
class GUIServiceListener : public ServiceListener<Price<Bond>> {
private:
  GUIService* guiService;
  chrono::steady_clock::time_point lastUpdateTime;
  static const int THROTTLE_MS = 300;
  
public:
  GUIServiceListener(GUIService* _guiService);
  
  virtual void ProcessAdd(Price<Bond> &data) override;
  virtual void ProcessRemove(Price<Bond> &data) override;
  virtual void ProcessUpdate(Price<Bond> &data) override;
};

#endif
