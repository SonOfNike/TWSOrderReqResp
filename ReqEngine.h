#pragma once

#include "ShmemManager.h"
#include "../Utils/Request.h"
#include "../Utils/Response.h"
#include "../Utils/SymbolIDManager.h"
#include <vector>
#include "EClientSocket.h"

class ReqEngine {
    // singletons
    ShmemManager* mShmemManager;
    SymbolIDManager* mSymIDManager;

    Request    currentReq;
    Response   newError;
    EClientSocket* mClient;

    OrderId m_nextOrderId;

    std::unordered_map<MyOrderId, OrderId> orderid_to_tws_id;

public:

    ReqEngine(){;}
    ~ReqEngine(){;}
    void startUp(EClientSocket* client, OrderId start_id);
    void shutDown();
    void run();
    void processReq(const int& index);
    OrderId getOrderId();
};