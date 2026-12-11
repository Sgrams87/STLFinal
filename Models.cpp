#include "Models.h"

#include <iostream>
#include <iomanip>
#include <stdexcept>

namespace
{
    bool isValidPriority(const std::string& priority)
    {
        return priority == "Low" ||
               priority == "Medium" ||
               priority == "High" ||
               priority == "Urgent";
    }

    bool isValidWorkOrderStatus(const std::string& status)
    {
        return status == "Pending" ||
               status == "In Progress" ||
               status == "On Hold" ||
               status == "Completed" ||
               status == "Cancelled";
    }

    bool isValidWorkstationStatus(const std::string& status)
    {
        return status == "Operational" ||
               status == "Under Maintenance" ||
               status == "Unavailable";
    }

    void validateText(const std::string& value, const std::string& fieldName)
    {
        if (value.empty())
        {
            throw std::invalid_argument(fieldName + " cannot be empty.");
        }
    }
}


// work orders

WorkOrder::WorkOrder(const std::string& workOrderID,
                     const std::string& productID,
                     int quantityOrdered,
                     const std::string& priority,
                     const std::string& dueDate)
    : WorkOrder(workOrderID, productID, quantityOrdered, 0,
                priority, "Pending", "", dueDate)
{
}


WorkOrder::WorkOrder(const std::string& workOrderID,
                     const std::string& productID,
                     int quantityOrdered,
                     int quantityCompleted,
                     const std::string& priority,
                     const std::string& status,
                     const std::string& assignedWorkstationID,
                     const std::string& dueDate)
    : workOrderID(workOrderID),
      productID(productID),
      quantityOrdered(quantityOrdered),
      quantityCompleted(quantityCompleted),
      priority(priority),
      status(status),
      assignedWorkstationID(assignedWorkstationID),
      dueDate(dueDate)
{
    validateText(workOrderID, "Work order ID");
    validateText(productID, "Product ID");
    validateText(dueDate, "Due date");

    if (quantityOrdered <= 0)
    {
        throw std::invalid_argument("Quantity ordered must be greater than zero.");
    }

    if (quantityCompleted < 0 || quantityCompleted > quantityOrdered)
    {
        throw std::invalid_argument("Invalid completed quantity.");
    }

    if (!isValidPriority(priority))
    {
        throw std::invalid_argument("Invalid work order priority.");
    }

    if (!isValidWorkOrderStatus(status))
    {
        throw std::invalid_argument("Invalid work order status.");
    }

    if (quantityCompleted > 0 && assignedWorkstationID.empty())
    {
        throw std::invalid_argument("Production requires an assigned workstation.");
    }

    if (status == "In Progress" && assignedWorkstationID.empty())
    {
        throw std::invalid_argument("An in-progress order requires a workstation.");
    }

    if (status == "Pending" && quantityCompleted > 0)
    {
        throw std::invalid_argument("A pending order cannot have completed units.");
    }

    if (status == "Completed" && quantityCompleted != quantityOrdered)
    {
        throw std::invalid_argument("A completed order must have all units produced.");
    }

    if (quantityCompleted == quantityOrdered && status != "Completed")
    {
        throw std::invalid_argument("A fully produced order must be completed.");
    }
}


std::string WorkOrder::getWorkOrderID() const
{
    return workOrderID;
}

std::string WorkOrder::getProductID() const
{
    return productID;
}

int WorkOrder::getQuantityOrdered() const
{
    return quantityOrdered;
}

int WorkOrder::getQuantityCompleted() const
{
    return quantityCompleted;
}

int WorkOrder::getRemainingQuantity() const
{
    return quantityOrdered - quantityCompleted;
}

std::string WorkOrder::getPriority() const
{
    return priority;
}

std::string WorkOrder::getStatus() const
{
    return status;
}

std::string WorkOrder::getAssignedWorkstationID() const
{
    return assignedWorkstationID;
}

std::string WorkOrder::getDueDate() const
{
    return dueDate;
}

double WorkOrder::getProductionProgress() const
{
    return (static_cast<double>(quantityCompleted) / quantityOrdered) * 100.0;
}


bool WorkOrder::setPriority(const std::string& newPriority)
{
    if (!isValidPriority(newPriority))
    {
        return false;
    }

    if (status == "Completed" || status == "Cancelled")
    {
        return false;
    }

    priority = newPriority;
    return true;
}


bool WorkOrder::setStatus(const std::string& newStatus)
{
    if (!isValidWorkOrderStatus(newStatus))
    {
        return false;
    }

    if (status == "Completed" || status == "Cancelled")
    {
        return false;
    }

    if (newStatus == "In Progress" && assignedWorkstationID.empty())
    {
        return false;
    }

    if (newStatus == "Completed" && quantityCompleted != quantityOrdered)
    {
        return false;
    }

    if (newStatus == "Pending" && quantityCompleted > 0)
    {
        return false;
    }

    status = newStatus;
    return true;
}


void WorkOrder::setDueDate(const std::string& newDueDate)
{
    validateText(newDueDate, "Due date");
    dueDate = newDueDate;
}


bool WorkOrder::assignWorkstation(const std::string& workstationID)
{
    if (workstationID.empty() ||
        status == "Completed" ||
        status == "Cancelled")
    {
        return false;
    }

    assignedWorkstationID = workstationID;
    return true;
}


bool WorkOrder::updateProgress(int newQuantityCompleted)
{
    if (status == "Completed" || status == "Cancelled")
    {
        return false;
    }

    if (newQuantityCompleted < 0 ||
        newQuantityCompleted > quantityOrdered)
    {
        return false;
    }

    if (newQuantityCompleted > 0 && assignedWorkstationID.empty())
    {
        return false;
    }

    quantityCompleted = newQuantityCompleted;

    if (quantityCompleted == quantityOrdered)
    {
        status = "Completed";
    }
    else if (quantityCompleted > 0 && status == "Pending")
    {
        status = "In Progress";
    }

    return true;
}


void WorkOrder::display() const
{
    std::cout << "Work Order: " << workOrderID
              << " | Product: " << productID
              << " | Ordered: " << quantityOrdered
              << " | Completed: " << quantityCompleted
              << " | Remaining: " << getRemainingQuantity()
              << " | Priority: " << priority
              << " | Status: " << status
              << " | Workstation: "
              << (assignedWorkstationID.empty() ? "Unassigned" : assignedWorkstationID)
              << " | Due: " << dueDate
              << " | Progress: " << std::fixed << std::setprecision(1)
              << getProductionProgress() << "%\n";
}


//product

Product::Product(const std::string& productID,
                 const std::string& productName,
                 const std::string& category,
                 double estimatedProductionTimePerUnit,
                 double manufacturingCostPerUnit)
    : productID(productID),
      productName(productName),
      category(category),
      estimatedProductionTimePerUnit(estimatedProductionTimePerUnit),
      manufacturingCostPerUnit(manufacturingCostPerUnit)
{
    validateText(productID, "Product ID");
    validateText(productName, "Product name");
    validateText(category, "Product category");

    if (estimatedProductionTimePerUnit <= 0)
    {
        throw std::invalid_argument("Estimated production time must be greater than zero.");
    }

    if (manufacturingCostPerUnit < 0)
    {
        throw std::invalid_argument("Manufacturing cost cannot be negative.");
    }
}


std::string Product::getProductID() const
{
    return productID;
}

std::string Product::getProductName() const
{
    return productName;
}

std::string Product::getCategory() const
{
    return category;
}

double Product::getEstimatedProductionTimePerUnit() const
{
    return estimatedProductionTimePerUnit;
}

double Product::getManufacturingCostPerUnit() const
{
    return manufacturingCostPerUnit;
}


void Product::setProductName(const std::string& newName)
{
    validateText(newName, "Product name");
    productName = newName;
}

void Product::setCategory(const std::string& newCategory)
{
    validateText(newCategory, "Product category");
    category = newCategory;
}

void Product::setEstimatedProductionTimePerUnit(double newTime)
{
    if (newTime <= 0)
    {
        throw std::invalid_argument("Estimated production time must be greater than zero.");
    }

    estimatedProductionTimePerUnit = newTime;
}

void Product::setManufacturingCostPerUnit(double newCost)
{
    if (newCost < 0)
    {
        throw std::invalid_argument("Manufacturing cost cannot be negative.");
    }

    manufacturingCostPerUnit = newCost;
}


void Product::display() const
{
    std::cout << "Product ID: " << productID
              << " | Name: " << productName
              << " | Category: " << category
              << " | Production Time: " << estimatedProductionTimePerUnit
              << " hours/unit"
              << " | Manufacturing Cost: $" << std::fixed
              << std::setprecision(2) << manufacturingCostPerUnit
              << "/unit\n";
}


//work station

Workstation::Workstation(const std::string& workstationID,
                         const std::string& workstationName,
                         const std::string& department,
                         const std::string& operationalStatus)
    : workstationID(workstationID),
      workstationName(workstationName),
      department(department),
      operationalStatus(operationalStatus)
{
    validateText(workstationID, "Workstation ID");
    validateText(workstationName, "Workstation name");
    validateText(department, "Department");

    if (!isValidWorkstationStatus(operationalStatus))
    {
        throw std::invalid_argument("Invalid workstation status.");
    }
}


std::string Workstation::getWorkstationID() const
{
    return workstationID;
}

std::string Workstation::getWorkstationName() const
{
    return workstationName;
}

std::string Workstation::getDepartment() const
{
    return department;
}

std::string Workstation::getOperationalStatus() const
{
    return operationalStatus;
}


void Workstation::setWorkstationName(const std::string& newName)
{
    validateText(newName, "Workstation name");
    workstationName = newName;
}

void Workstation::setDepartment(const std::string& newDepartment)
{
    validateText(newDepartment, "Department");
    department = newDepartment;
}

bool Workstation::setOperationalStatus(const std::string& newStatus)
{
    if (!isValidWorkstationStatus(newStatus))
    {
        return false;
    }

    operationalStatus = newStatus;
    return true;
}


bool Workstation::isOperational() const
{
    return operationalStatus == "Operational";
}


void Workstation::display() const
{
    std::cout << "Workstation ID: " << workstationID
              << " | Name: " << workstationName
              << " | Department: " << department
              << " | Status: " << operationalStatus << '\n';
}
