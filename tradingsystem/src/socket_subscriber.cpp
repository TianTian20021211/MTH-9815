/**
 * socket_subscriber.cpp
 * Separate process that subscribes to socket and prints received data
 * Used for Execution and Streaming services
 */

#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <string>

using namespace std;

void subscribeSocket(int port, const string& serviceName) {
  // Create socket
  int sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd < 0) {
    cerr << "Error creating socket for " << serviceName << endl;
    return;
  }
  
  // Connect to server
  struct sockaddr_in serv_addr;
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_port = htons(port);
  inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);
  
  cout << "Connecting to " << serviceName << " on port " << port << "..." << endl;
  
  if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
    cerr << "Error connecting to " << serviceName << " on port " << port << endl;
    close(sockfd);
    return;
  }
  
  cout << "Connected! Receiving data from " << serviceName << "..." << endl;
  
  // Receive and print data
  char buffer[4096];
  while (true) {
    int n = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
    if (n <= 0) {
      break;
    }
    
    buffer[n] = '\0';
    cout << "[" << serviceName << "] " << buffer;
    cout.flush();
  }
  
  close(sockfd);
  cout << "Disconnected from " << serviceName << endl;
}

int main(int argc, char* argv[]) {
  if (argc != 3) {
    cerr << "Usage: " << argv[0] << " <port> <service_name>" << endl;
    return 1;
  }
  
  int port = atoi(argv[1]);
  string serviceName = argv[2];
  
  subscribeSocket(port, serviceName);
  
  return 0;
}

