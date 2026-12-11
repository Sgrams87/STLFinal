#pragma once

#include <string>

class WorkOrder
{
private:
    std::string workOrderID;
    std::string productID;
    int quantityOrdered;
    int quantityCompleted;
    std::string priority;
    std::string status;
    std::string assignedWorkstationID;
    std::string dueDate;

public:
    WorkOrder(const std::string& workOrderID,
              const std::string& productID,
              int quantityOrdered,
              const std::string& priority,
              const std::string& dueDate);

    WorkOrder(const std::string& workOrderID,
              const std::string& productID,
              int quantityOrdered,
              int quantityCompleted,
              const std::string& priority,
              const std::string& status,
              const std::string& assignedWorkstationID,
              const std::string& dueDate);

    std::string getWorkOrderID() const;
    std::string getProductID() const;
    int getQuantityOrdered() const;
    int getQuantityCompleted() const;
    int getRemainingQuantity() const;
    std::string getPriority() const;
    std::string getStatus() const;
    std::string getAssignedWorkstationID() const;
    std::string getDueDate() const;
    double getProductionProgress() const;

    bool setPriority(const std::string& newPriority);
    bool setStatus(const std::string& newStatus);
    void setDueDate(const std::string& newDueDate);

    bool assignWorkstation(const std::string& workstationID);
    bool updateProgress(int newQuantityCompleted);

    void display() const;
};


class Product
{
private:
    std::string productID;
    std::string productName;
    std::string category;
    double estimatedProductionTimePerUnit;
    double manufacturingCostPerUnit;

public:
    Product(const std::string& productID,
            const std::string& productName,
            const std::string& category,
            double estimatedProductionTimePerUnit,
            double manufacturingCostPerUnit);

    std::string getProductID() const;
    std::string getProductName() const;
    std::string getCategory() const;
    double getEstimatedProductionTimePerUnit() const;
    double getManufacturingCostPerUnit() const;

    void setProductName(const std::string& newName);
    void setCategory(const std::string& newCategory);
    void setEstimatedProductionTimePerUnit(double newTime);
    void setManufacturingCostPerUnit(double newCost);

    void display() const;
};


class Workstation
{
private:
    std::string workstationID;
    std::string workstationName;
    std::string department;
    std::string operationalStatus;

public:
    Workstation(const std::string& workstationID,
                const std::string& workstationName,
                const std::string& department,
                const std::string& operationalStatus);

    std::string getWorkstationID() const;
    std::string getWorkstationName() const;
    std::string getDepartment() const;
    std::string getOperationalStatus() const;

    void setWorkstationName(const std::string& newName);
    void setDepartment(const std::string& newDepartment);
    bool setOperationalStatus(const std::string& newStatus);

    bool isOperational() const;

    void display() const;
};
