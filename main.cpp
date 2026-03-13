#include <iostream>
#include "EClientSocket.h"
#include "EReader.h"
#include "EReaderOSSignal.h"
#include "ListenerWrapper.h" // The EWrapper you just created
#include <thread>
#include <chrono>
#include "ReqEngine.h"

ReqEngine       gReqEngine;

int main() {
    // 1. Initialize core components
    ListenerWrapper wrapper;
    EReaderOSSignal signal(2000); // 2-second timeout for the signal
    EClientSocket client(&wrapper, &signal);

    client.setConnectOptions("+PACEAPI");
    // 2. Connect to the Gateway (Default Paper Port: 4002)
    // Client ID can be any unique integer for this connection
    if (!client.eConnect("127.0.0.1", 7497, 999, false)) {
        std::cerr << "Failed to connect to IB Gateway" << std::endl;
        return -1;
    }

    std::cout << "Connected to IB Gateway" << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    // 3. Start the EReader Thread
    // The EReader is only created AFTER a successful connection
    EReader reader(&client, &signal);
    reader.start();

    std::cout << "Reader started" << std::endl;

    // 4. Start the Message Processing Loop (The "Pump")
    // This loop dispatches messages to your EWrapper callbacks
    std::thread msgLoop([&]() {
        std::cout << "Thread is alive..." << std::endl;
        while (client.isConnected()) {
            signal.waitForSignal();
            reader.processMsgs();
        }
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(2000));
    std::cout << "StartAPI" << std::endl;
    client.startApi();

    // 5. Wait for nextValidId before placing orders
    // In a real bot, you'd use a condition variable or flag here.
    while(true){
        if(wrapper.m_got_next_orderid.load(std::memory_order_acquire)) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    std::cout << "Got next ID" << std::endl;

    gReqEngine.startUp(&client, wrapper.m_nextOrderId);

    gReqEngine.run();

    gReqEngine.shutDown();

    // Cleanup
    client.eDisconnect();
    if (msgLoop.joinable()) msgLoop.join();

    return 0;
}