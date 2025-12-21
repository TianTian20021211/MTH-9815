/**
 * bondexecutionsocketconnector.cpp
 * Socket publisher connector for Execution service implementations
 */

#include "bondexecutionsocketconnector.hpp"
#include <sstream>
#include <iomanip>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

BondExecutionSocketConnector::BondExecutionSocketConnector(int _port) : port(_port), sockfd(-1), connected(false) {}

void BondExecutionSocketConnector::Publish(ExecutionOrder<Bond> &data) {
  if (!connected || sockfd < 0) {
    // Try to connect
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) return;
    
    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);
    
    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
      close(sockfd);
      sockfd = -1;
      return;
    }
    connected = true;
  }
  
  // Serialize execution order
  // Note: ExecutionOrder doesn't expose side directly, use a default
  ostringstream oss;
  oss << GetTimestamp() << ","
      << data.GetOrderId() << ","
      << data.GetProduct().GetProductId() << ","
      << "BID" << ","  // Side not directly accessible, using default
      << PriceUtils::DecimalToFractional(data.GetPrice()) << ","
      << data.GetVisibleQuantity() << ","
      << data.GetHiddenQuantity() << "\n";
  
  string message = oss.str();
  send(sockfd, message.c_str(), message.length(), 0);
}

BondExecutionSocketConnector::~BondExecutionSocketConnector() {
  if (sockfd >= 0) close(sockfd);
}

