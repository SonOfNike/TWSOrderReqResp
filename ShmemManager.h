#pragma once

#include "../Utils/ReqShmem.h"
#include "../Utils/RespShmem.h"
#include "../Utils/ErrorShmem.h"
#include "../Utils/Request.h"
#include "../Utils/Response.h"
#include <mutex>
#include <unordered_map>
#include "Order.h"

struct SymIdOrderId {
    MyOrderId m_order_id;
    SymbolId m_sym_id;
};

class ShmemManager {
private:
    ReqShmem* req_shmem = nullptr;
    int32_t next_req_read_index[TRADE_WTHREADS];
    int32_t next_req_read_page[TRADE_WTHREADS];

    RespShmem* resp_shmem = nullptr;

    static ShmemManager* uniqueInstance;
    ShmemManager(){;}

public:
    std::mutex mapMutex;
    std::unordered_map<OrderId, SymIdOrderId> tws_id_to_sym_and_order_ids;

    static ShmemManager* getInstance();
    void startUp();
    void shutDown();
    bool gotReq(const int& index);
    void getReq(Request& newReq, const int& index);
    void write_resp(const Response& _response, const int& index);
};