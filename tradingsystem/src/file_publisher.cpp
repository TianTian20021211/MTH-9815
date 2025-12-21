/**
 * file_publisher.cpp
 * Separate process that reads from files and publishes via sockets
 * Can be used for prices.txt, trades.txt, marketdata.txt, inquiries.txt
 */

#include <iostream>
#include <fstream>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <thread>
#include <chrono>

using namespace std;

void publishFile(const string& filename, int port) {
  // Create socket
  int sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd < 0) {
    cerr << "Error creating socket for " << filename << endl;
    return;
  }
  
  // Set socket options
  int opt = 1;
  setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
  
  // Bind socket
  struct sockaddr_in serv_addr;
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_addr.s_addr = INADDR_ANY;
  serv_addr.sin_port = htons(port);
  
  if (::bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
    cerr << "Error binding socket for " << filename << " on port " << port << endl;
    close(sockfd);
    return;
  }
  
  // Listen for connections
  if (listen(sockfd, 1) < 0) {
    cerr << "Error listening on socket for " << filename << endl;
    close(sockfd);
    return;
  }
  
  cout << "Waiting for connection on port " << port << " for " << filename << "..." << endl;
  
  // Accept connection
  struct sockaddr_in cli_addr;
  socklen_t cli_len = sizeof(cli_addr);
  int newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, &cli_len);
  if (newsockfd < 0) {
    cerr << "Error accepting connection for " << filename << endl;
    close(sockfd);
    return;
  }
  
  cout << "Connected! Publishing " << filename << "..." << endl;
  
  // Read file and send data
  ifstream file(filename);
  if (!file.is_open()) {
    cerr << "Error opening file: " << filename << endl;
    close(newsockfd);
    close(sockfd);
    return;
  }
  
  string line;
  while (getline(file, line)) {
    if (line.empty()) continue;
    
    // Send line with newline
    line += "\n";
    if (send(newsockfd, line.c_str(), line.length(), 0) < 0) {
      cerr << "Error sending data for " << filename << endl;
      break;
    }
    
    // Small delay to avoid overwhelming the receiver
    this_thread::sleep_for(chrono::microseconds(100));
  }
  
  file.close();
  close(newsockfd);
  close(sockfd);
  cout << "Finished publishing " << filename << endl;
}

int main(int argc, char* argv[]) {
  if (argc != 3) {
    cerr << "Usage: " << argv[0] << " <filename> <port>" << endl;
    return 1;
  }
  
  string filename = argv[1];
  int port = atoi(argv[2]);
  
  publishFile(filename, port);
  
  return 0;
}

