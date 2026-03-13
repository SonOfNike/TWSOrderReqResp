#include "ReqEngine.h"
#include "Order.h"
#include "OrderCancel.h"
#include <iostream>
#include "Decimal.h"
#include <mutex>

void ReqEngine::startUp(EClientSocket* client, OrderId _nextOrderId){
    mSymIDManager = SymbolIDManager::getInstance();
    mShmemManager = ShmemManager::getInstance();

    mClient = client;
    m_nextOrderId = _nextOrderId;

    mSymIDManager->startUp();
    mShmemManager->startUp();

    Contract contract;
    contract.symbol = "AAPL";
    contract.secType = "STK";
    contract.currency = "USD";
    contract.exchange = "SMART";

    mClient->reqContractDetails(100, contract);
}

void ReqEngine::shutDown(){
    mShmemManager->shutDown();
    mSymIDManager->shutDown();

    delete mShmemManager;
    delete mSymIDManager;
}

void ReqEngine::run(){
    while(true){
        if(mShmemManager->gotReq()){
            processReq();
        }
    }
}

void ReqEngine::processReq(){
    mShmemManager->getReq(currentReq);

    if(currentReq.m_type == req_type::NEWORDER){
        Contract contract;
        contract.symbol = mSymIDManager->getTicker(currentReq.m_symbolId);
        contract.secType = "STK";
        contract.currency = "USD";

        Order order;
        order.totalQuantity = DecimalFunctions::doubleToDecimal(double(currentReq.m_order_quant)); // Using the Intel library

        // Types:  LMT, MKT
        order.orderType = "LMT";

        order.lmtPrice = double(currentReq.m_req_price) / 10000.0;

        // DAY types:  DAY, GTC, IOC, GTD
        order.tif = "DAY";
        order.transmit = true;

        switch(currentReq.m_order_type){
            case order_type::VISIBLEARCA:
                contract.exchange = "ARCA";
                order.hidden = false;
                break;
            case order_type::VISIBLENYSE:
                contract.exchange = "NYSE";
                order.hidden = false;
                break;
            case order_type::HIDDENNASD:
                contract.exchange = "NASDAQ";
                order.hidden = true;
                break;
        }

        // exchange values: NYSE, AMEX, ISLAND (NASDAQ), ARCA, BATS, IEX, EDGEA, SMART

        // true for iceberg/hidden, false for visible

        // if hidden is true amount of visible size
        //order.displaySize = 

        
        if(currentReq.m_order_side == side::BUY){
            order.action = "BUY";
        }
        else if(currentReq.m_order_side == side::SELL){
            order.action = "SELL";
        }

        order.orderRef = std::to_string(currentReq.m_order_id);

        OrderId new_id = getOrderId();
        
        mClient->placeOrder(new_id, contract, order);

        orderid_to_tws_id[currentReq.m_order_id] = new_id;

        SymIdOrderId new_obj;
        new_obj.m_order_id = currentReq.m_order_id;
        new_obj.m_sym_id = currentReq.m_symbolId;

        std::lock_guard<std::mutex> lock(mShmemManager->mapMutex);
        mShmemManager->tws_id_to_sym_and_order_ids[new_id] = new_obj;

        std::cout << "Order sent to IB Gateway" << std::endl;
    }
    else if(currentReq.m_type == req_type::MODORDER){
        Contract contract;
        contract.symbol = mSymIDManager->getTicker(currentReq.m_symbolId);
        contract.secType = "STK";
        contract.currency = "USD";

        // exchange values: NYSE, AMEX, ISLAND (NASDAQ), ARCA, BATS, IEX, EDGEA, SMART

        Order order;
        order.totalQuantity = DecimalFunctions::doubleToDecimal(double(currentReq.m_order_quant)); // Using the Intel library

        // Types:  LMT, MKTdoubleToDecimal(
        order.orderType = "LMT";

        order.lmtPrice = double(currentReq.m_req_price) / 10000.0;

        // DAY types:  DAY, GTC, IOC, GTD
        order.tif = "DAY";
        order.transmit = true;
        // true for iceberg/hidden, false for visible
    
        // if hidden is true amount of visible size
        //order.displaySize = 

        switch(currentReq.m_order_type){
            case order_type::VISIBLEARCA:
                contract.exchange = "ARCA";
                order.hidden = false;
                break;
            case order_type::VISIBLENYSE:
                contract.exchange = "NYSE";
                order.hidden = false;
                break;
            case order_type::HIDDENNASD:
                contract.exchange = "NASDAQ";
                order.hidden = true;
                break;
        }

        
        if(currentReq.m_order_side == side::BUY){
            order.action = "BUY";
        }
        else if(currentReq.m_order_side == side::SELL){
            order.action = "SELL";
        }

        order.orderRef = std::to_string(currentReq.m_order_id);
        
        mClient->placeOrder(orderid_to_tws_id[currentReq.m_order_id], contract, order);
    }
    else if(currentReq.m_type == req_type::CANCEL){
        if(orderid_to_tws_id.find(currentReq.m_order_id) != orderid_to_tws_id.end()){
            OrderCancel oc;
            mClient->cancelOrder(orderid_to_tws_id[currentReq.m_order_id], oc);
            std::cout << "Cancel sent to IB Gateway" << std::endl;
        }
    }
    else if(currentReq.m_type == req_type::GETETB){
        Contract contract;
        contract.symbol = mSymIDManager->getTicker(currentReq.m_symbolId);
        contract.secType = "STK";
        contract.currency = "USD";
        contract.exchange = "SMART";

        mClient->reqMktData(currentReq.m_symbolId, contract, "236", false, false, TagValueListSPtr());

        std::cout << "Get ETB sent to IB Gateway" << std::endl;
    }
}

OrderId ReqEngine::getOrderId(){
    return m_nextOrderId++;
}