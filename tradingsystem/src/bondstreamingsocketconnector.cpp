/**
 * bondstreamingsocketconnector.cpp
 * Socket publisher connector for Streaming service implementations
 */

#include "bondstreamingsocketconnector.hpp"
#include <sstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

BondStreamingSocketConnector::BondStreamingSocketConnector(int _port) : port(_port), sockfd(-1), connected(false) {}

void BondStreamingSocketConnector::Publish(PriceStream<Bond> &data) {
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
  
  // Serialize price stream
  const PriceStreamOrder& bidOrder = data.GetBidOrder();
  const PriceStreamOrder& offerOrder = data.GetOfferOrder();
  
  ostringstream oss;
  oss << GetTimestamp() << ","
      << data.GetProduct().GetProductId() << ","
      << PriceUtils::DecimalToFractional(bidOrder.GetPrice()) << ","
      << bidOrder.GetVisibleQuantity() << ","
      << bidOrder.GetHiddenQuantity() << ","
      << PriceUtils::DecimalToFractional(offerOrder.GetPrice()) << ","
      << offerOrder.GetVisibleQuantity() << ","
      << offerOrder.GetHiddenQuantity() << "\n";
  
  string message = oss.str();
  send(sockfd, message.c_str(), message.length(), 0);
}

BondStreamingSocketConnector::~BondStreamingSocketConnector() {
  if (sockfd >= 0) close(sockfd);
}

