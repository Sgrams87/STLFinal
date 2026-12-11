#pragma once
#ifndef GRAMS_MANUFACTURINGSYSTEM_H
#define GRAMS_MANUFACTURINGSYSTEM_H

#include "Models.h"
#include<cstddef>
#include <map>
#include <queue>
#include <string>
#include <vector>
#include <iosfwd>

class ManufacturingSystem
{
private:
    std::vector<WorkOrder> workOrders;

    std::map<std::string, Product> products;

    std::map<std::string, Workstation> workstations;

    std::queue<std::string> pendingWorkOrders;

    std::string dataDirectory;

    void rebuildPendingQueue();

    bool isActiveStatus(const std::string& status) const;

public:
    explicit ManufacturingSystem(const std::string& dataDirectory = "data");

    // File management
    bool loadData();
    bool saveData() const;
    bool exportProductionReport(const std::string& filename) const;

    // Work order management
    bool addWorkOrder(const WorkOrder& workOrder);
    bool assignWorkOrder(const std::string& workOrderID,
                         const std::string& workstationID);

    bool updateProductionProgress(const std::string& workOrderID,
                                  int quantityCompleted);

    bool updateWorkOrderPriority(const std::string& workOrderID,
                                 const std::string& newPriority);

    bool updateWorkOrderStatus(const std::string& workOrderID,
                               const std::string& newStatus);

    bool addProduct(const Product& product);

    bool updateProduct(const std::string& productID,
                      const std::string& newName,
                      const std::string& newCategory,
                      double newProductionTime,
                      double newManufacturingCost);

    bool removeProduct(const std::string& productID);

    bool addWorkstation(const Workstation& workstation);

    bool updateWorkstation(const std::string& workstationID,
                           const std::string& newName,
                           const std::string& newDepartment,
                           const std::string& newStatus);

    bool removeWorkstation(const std::string& workstationID);

    //search
    const WorkOrder* findWorkOrder(const std::string& workOrderID) const;

    const Product* findProduct(const std::string& productID) const;

    const Workstation* findWorkstation(const std::string& workstationID) const;

    const WorkOrder* getNextPendingWorkOrder() const;

    // sorting and filtering
    std::vector<WorkOrder> getSortedWorkOrders(const std::string& sortBy) const;

    std::vector<WorkOrder> filterWorkOrders(
        const std::string& status = "",
        const std::string& workstationID = "",
        const std::string& productID = "",
        const std::string& priority = "") const;

    // accessing the collection
    const std::vector<WorkOrder>& getWorkOrders() const;

    const std::map<std::string, Product>& getProducts() const;

    const std::map<std::string, Workstation>& getWorkstations() const;

    std::size_t getPendingWorkOrderCount() const;

    //reporting
    void displayProductionReport(std::ostream& output) const;
};

#endif
