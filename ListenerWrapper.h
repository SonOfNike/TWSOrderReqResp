#include "DefaultEWrapper.h"
#include "Execution.h"
#include "Order.h"
#include "OrderState.h"
#include "Decimal.h"
#include <iostream>
#include <atomic>
#include "../Utils/Response.h"
#include "../Utils/SymbolIDManager.h"
#include "ShmemManager.h"

class ListenerWrapper : public DefaultEWrapper {
public:
    // 1. Handle overall Order status (The "State Machine")
    void orderStatus(OrderId orderId, const std::string& status, Decimal filled,
                     Decimal remaining, double avgFillPrice, long long permId, int parentId,
                     double lastFillPrice, int clientId, const std::string& whyHeld, 
                     double mktCapPrice) override {
    }

    void openOrder( OrderId orderId, const Contract& contract, const Order& order, const OrderState& _order_state) override { 
        if (_order_state.status == "Cancelled") {
            currentResponse.clear();
            currentResponse.m_type = resp_type::CANCEL_CONFIRM;
            std::lock_guard<std::mutex> lock(ShmemManager::getInstance()->mapMutex);
            currentResponse.m_symbolId = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[orderId].m_sym_id;
            currentResponse.m_order_id = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[orderId].m_order_id;

            ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);
        }
        else if(_order_state.status == "Inactive") {
            currentResponse.clear();
            currentResponse.m_type = resp_type::ORDER_REJECT;
            std::lock_guard<std::mutex> lock(ShmemManager::getInstance()->mapMutex);
            currentResponse.m_symbolId = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[orderId].m_sym_id;
            currentResponse.m_order_id = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[orderId].m_order_id;

            ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);
        }
        else if(_order_state.status == "Submitted") {
            currentResponse.clear();
            currentResponse.m_type = resp_type::NEWORDER_CONFIRM;
            std::lock_guard<std::mutex> lock(ShmemManager::getInstance()->mapMutex);
            currentResponse.m_symbolId = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[orderId].m_sym_id;
            currentResponse.m_order_id = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[orderId].m_order_id;
            currentResponse.m_resp_price = Price(order.lmtPrice * DOLLAR);
            currentResponse.m_resp_quant = order.totalQuantity;

            ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);
        }
    }

    // 2. Handle specific Execution details (The "Transaction Logs")
    void execDetails(int reqId, const Contract& contract, const Execution& execution) override {
        currentResponse.clear();
        currentResponse.m_type = resp_type::TRADE_CONFIRM;
        std::lock_guard<std::mutex> lock(ShmemManager::getInstance()->mapMutex);
        currentResponse.m_symbolId = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[execution.orderId].m_sym_id;
        currentResponse.m_order_id = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[execution.orderId].m_order_id;
        currentResponse.m_resp_price = Price(execution.price * DOLLAR);
        currentResponse.m_resp_quant = execution.shares;

        if(execution.side == "BOT") currentResponse.m_side = side::BUY;
        else currentResponse.m_side = side::SELL;

        ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);
    }

    // 3. Mandatory error handling
    void error(int id, time_t errorTime, int errorCode, const std::string& errorString, const std::string& advancedOrderRejectJson) override {
        if (errorCode == 201) {
            // Handle ORDER REJECTION (e.g., Margin issue)
            currentResponse.clear();
            currentResponse.m_type = resp_type::ORDER_REJECT;
            std::lock_guard<std::mutex> lock(ShmemManager::getInstance()->mapMutex);
            currentResponse.m_symbolId = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[id].m_sym_id;
            currentResponse.m_order_id = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[id].m_order_id;

            ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);
            return;
        } 
        else if (errorCode == 135 || errorCode == 161 || errorCode == 10148 || errorCode == 10147) {
            // Handle CANCEL REJECTION (e.g., Order already filled)
            currentResponse.clear();
            currentResponse.m_type = resp_type::CANCEL_REJECT;
            std::lock_guard<std::mutex> lock(ShmemManager::getInstance()->mapMutex);
            currentResponse.m_symbolId = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[id].m_sym_id;
            currentResponse.m_order_id = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[id].m_order_id;

            ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);
            return;
        }
        else if (errorCode == 110 || errorCode == 104) {
            // Handle CANCEL REJECTION (e.g., Order already filled)
            currentResponse.clear();
            currentResponse.m_type = resp_type::MOD_REJECT;
            std::lock_guard<std::mutex> lock(ShmemManager::getInstance()->mapMutex);
            currentResponse.m_symbolId = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[id].m_sym_id;
            currentResponse.m_order_id = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[id].m_order_id;

            ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);
            return;
        }
        else if (errorCode == 202) {
            currentResponse.clear();
            currentResponse.m_type = resp_type::CANCEL_CONFIRM;
            std::lock_guard<std::mutex> lock(ShmemManager::getInstance()->mapMutex);
            currentResponse.m_symbolId = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[id].m_sym_id;
            currentResponse.m_order_id = ShmemManager::getInstance()->tws_id_to_sym_and_order_ids[id].m_order_id;

            ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);

            return;
        }

        std::cout << "Error: " << errorCode << std::endl;
        std::cout << "Error Message: " << errorString << std::endl;
    }

    void tickGeneric(TickerId tickerId, TickType tickType, double value) {
        if (tickType == 165 || tickType == 46) { // SHORTABLE
            if (value > 2.5) {
                currentResponse.clear();
                currentResponse.m_type = resp_type::ETB_INFO;
                currentResponse.m_symbolId = tickerId;
                currentResponse.m_resp_quant = 1;

                ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);

                std::cout << "Got ETB from gateway" << std::endl;
            } 
            else {
                currentResponse.clear();
                currentResponse.m_type = resp_type::ETB_INFO;
                currentResponse.m_symbolId = tickerId;
                currentResponse.m_resp_quant = 0;

                ShmemManager::getInstance()->write_resp(currentResponse, currentResponse.m_symbolId % TRADE_WTHREADS);

                std::cout << "Got Not ETB from gateway" << std::endl;
            }
        }
    }

    // 4. Critical: Receive the starting Order ID
    void nextValidId(OrderId orderId) override {
        m_nextOrderId = orderId;
        m_got_next_orderid.store(true, std::memory_order_release);

        std::cout << "Listener got nextValidId from gateway" << std::endl;
    }

    void connectAck() override{
        std::cout << "Connection Acknowledged by Gateway!" << std::endl;
    }

    void connectionClosed() override{
        std::cout << "Connection Lost!" << std::endl;
    }

    void contractDetails(int reqId, const ContractDetails& contractDetails) override {
        // This string contains a comma-separated list of every 
        // exchange the Gateway currently accepts for this ticker.
        std::cout << "Accepted Exchanges: " << contractDetails.validExchanges << std::endl;

        // if(contractDetails.shortable){
        //     currentResponse.clear();
        //     currentResponse.m_type = resp_type::ETB_INFO;
        //     currentResponse.m_symbolId = reqId;
        //     currentResponse.m_resp_quant = 1;

        //     ShmemManager::getInstance()->write_resp(currentResponse);

        //     std::cout << "Got ETB from gateway" << std::endl;
        // }
        // else{
        //     currentResponse.clear();
        //     currentResponse.m_type = resp_type::ETB_INFO;
        //     currentResponse.m_symbolId = reqId;
        //     currentResponse.m_resp_quant = 0;

        //     ShmemManager::getInstance()->write_resp(currentResponse);

        //     std::cout << "Got Not ETB from gateway" << std::endl;
        // }
    }

    std::atomic<bool> m_got_next_orderid = false;
    OrderId m_nextOrderId;

    Response currentResponse;

    /* Note: EWrapper has ~60 other methods (tickPrice, position, etc). 
       In a "bare bones" setup, you can leave the others empty. 
    */
};