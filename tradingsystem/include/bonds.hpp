/**
 * bonds.hpp
 * Defines US Treasury bond data and utility functions
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BONDS_HPP
#define BONDS_HPP

#include "products.hpp"
#include <string>
#include <map>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <stdexcept>
#include "boost/date_time/gregorian/gregorian.hpp"

using namespace std;
using namespace boost::gregorian;

/**
 * Utility functions for fractional price notation
 */
class PriceUtils {
public:
  // Convert fractional notation (e.g., "100-001" or "100-25+") to decimal
  static double FractionalToDecimal(const string& fractional) {
    size_t dashPos = fractional.find('-');
    if (dashPos == string::npos) {
      return stod(fractional);
    }
    
    int whole = stoi(fractional.substr(0, dashPos));
    string fraction = fractional.substr(dashPos + 1);
    
    // Handle '+' notation (e.g., "25+" means 25.5/32)
    bool hasPlus = (fraction.back() == '+');
    if (hasPlus) {
      fraction = fraction.substr(0, fraction.length() - 1);
    }
    
    int xy = stoi(fraction);
    int z = hasPlus ? 4 : 0; // '+' means z=4 (half of 8)
    
    // xy is out of 32, z is out of 256
    double decimal = whole + (xy / 32.0) + (z / 256.0);
    return decimal;
  }
  
  // Convert decimal to fractional notation
  static string DecimalToFractional(double decimal) {
    int whole = static_cast<int>(decimal);
    double fractional = decimal - whole;
    
    // Convert to 32nds and 256ths
    int total256ths = static_cast<int>(round(fractional * 256));
    int xy = total256ths / 8;  // 32nds
    int z = total256ths % 8;    // 256ths remainder
    
    ostringstream oss;
    oss << whole << "-";
    
    if (z == 4) {
      // Use '+' notation for z=4
      oss << setfill('0') << setw(2) << xy << "+";
    } else {
      oss << setfill('0') << setw(2) << xy;
      if (z > 0) {
        oss << z;
      }
    }
    
    return oss.str();
  }
  
  // Get smallest tick increment (1/256)
  static double GetSmallestTick() {
    return 1.0 / 256.0;
  }
};

/**
 * US Treasury bond definitions
 * Using realistic CUSIPs and data for 2Y, 3Y, 5Y, 7Y, 10Y, 20Y, 30Y
 */
class BondService {
public:
  static map<string, Bond> GetBonds() {
    map<string, Bond> bonds;
    
    try {
      // 2Y Treasury - CUSIP: 912828XJ8 (example)
      date maturity2Y(2027, 12, 15);
      Bond bond2Y("912828XJ8", CUSIP, "T", 4.625, maturity2Y);
      bonds.insert(make_pair("2Y", bond2Y));
      
      // 3Y Treasury - CUSIP: 912828XK5
      date maturity3Y(2028, 12, 15);
      Bond bond3Y("912828XK5", CUSIP, "T", 4.75, maturity3Y);
      bonds.insert(make_pair("3Y", bond3Y));
      
      // 5Y Treasury - CUSIP: 912828XL3
      date maturity5Y(2030, 12, 15);
      Bond bond5Y("912828XL3", CUSIP, "T", 4.875, maturity5Y);
      bonds.insert(make_pair("5Y", bond5Y));
      
      // 7Y Treasury - CUSIP: 912828XM1
      date maturity7Y(2032, 12, 15);
      Bond bond7Y("912828XM1", CUSIP, "T", 5.0, maturity7Y);
      bonds.insert(make_pair("7Y", bond7Y));
      
      // 10Y Treasury - CUSIP: 912828XN9
      date maturity10Y(2035, 12, 15);
      Bond bond10Y("912828XN9", CUSIP, "T", 5.125, maturity10Y);
      bonds.insert(make_pair("10Y", bond10Y));
      
      // 20Y Treasury - CUSIP: 912828XP4
      date maturity20Y(2045, 12, 15);
      Bond bond20Y("912828XP4", CUSIP, "T", 5.25, maturity20Y);
      bonds.insert(make_pair("20Y", bond20Y));
      
      // 30Y Treasury - CUSIP: 912828XQ2
      date maturity30Y(2055, 12, 15);
      Bond bond30Y("912828XQ2", CUSIP, "T", 5.375, maturity30Y);
      bonds.insert(make_pair("30Y", bond30Y));
    } catch (const exception& e) {
      cerr << "Error creating bonds: " << e.what() << endl;
      throw;
    }
    
    return bonds;
  }
  
  // Get PV01 values (realistic values in dollars per million notional)
  static double GetPV01(const string& tenor) {
    if (tenor == "2Y") return 1.8;
    if (tenor == "3Y") return 2.7;
    if (tenor == "5Y") return 4.5;
    if (tenor == "7Y") return 6.2;
    if (tenor == "10Y") return 8.5;
    if (tenor == "20Y") return 14.0;
    if (tenor == "30Y") return 18.5;
    return 0.0;
  }
};

#endif

