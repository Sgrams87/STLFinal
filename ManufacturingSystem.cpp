#include "ManufacturingSystem.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <iterator>
#include <utility>

using namespace std;

// This file covers most of the application's logic
namespace
{
    vector<string> splitFields(const string& line)
    {
        vector<string> fields;
        stringstream stream(line);
        string field;

        while (getline(stream, field, '|'))
        {
            fields.push_back(field);
        }

        if (!line.empty() && line.back() == '|')
        {
            fields.emplace_back();
        }

        return fields;
    }


    int parseInteger(const string& value)
    {
        size_t position = 0;
        int result = stoi(value, &position);

        if (position != value.size())
        {
            throw invalid_argument("Invalid integer value.");
        }

        return result;
    }


    double parseDouble(const string& value)
    {
        size_t position = 0;
        double result = stod(value, &position);

        if (position != value.size() || !isfinite(result))
        {
            throw invalid_argument("Invalid decimal value.");
        }

        return result;
    }


    bool hasInvalidFileCharacter(const string& value)
    {
        return value.find_first_of("|\r\n") != string::npos;
    }


    int getPriorityRank(const string& priority)
    {
        if (priority == "Urgent") return 4;
        if (priority == "High") return 3;
        if (priority == "Medium") return 2;
        if (priority == "Low") return 1;

        return 0;
    }
}

ManufacturingSystem::ManufacturingSystem(const string& dataDirectory)
    : dataDirectory(dataDirectory)
{
}


// Pending work order queue!

void ManufacturingSystem::rebuildPendingQueue()
{
    pendingWorkOrders = queue<string>();

    for (const WorkOrder& order : workOrders)
    {
        if (order.getStatus() == "Pending" &&
            order.getAssignedWorkstationID().empty())
        {
            pendingWorkOrders.push(order.getWorkOrderID());
        }
    }
}


size_t ManufacturingSystem::getPendingWorkOrderCount() const
{
    return pendingWorkOrders.size();
}


const WorkOrder* ManufacturingSystem::getNextPendingWorkOrder() const
{
    if (pendingWorkOrders.empty())
    {
        return nullptr;
    }

    return findWorkOrder(pendingWorkOrders.front());
}

bool ManufacturingSystem::loadData()
{
    ifstream productFile(dataDirectory + "/products.txt");
    ifstream workstationFile(dataDirectory + "/workstations.txt");
    ifstream workOrderFile(dataDirectory + "/workorders.txt");

    if (!productFile || !workstationFile || !workOrderFile)
    {
        cerr << "Unable to open one or more data files in: "
                  << dataDirectory << '\n';

        return false;
    }

    map<string, Product> loadedProducts;
    map<string, Workstation> loadedWorkstations;
    vector<WorkOrder> loadedWorkOrders;

    string line;
    int lineNumber = 0;

    try
    {
        // Load products

        while (getline(productFile, line))
        {
            ++lineNumber;

            if (line.empty() || line[0] == '#')
            {
                continue;
            }

            vector<string> fields = splitFields(line);

            if (fields.size() != 5)
            {
                throw invalid_argument("Incorrect number of product fields.");
            }

            Product product(
                fields[0],
                fields[1],
                fields[2],
                parseDouble(fields[3]),
                parseDouble(fields[4])
            );

            if (!loadedProducts.emplace(
                    product.getProductID(), product).second)
            {
                throw invalid_argument("Duplicate product ID.");
            }
        }


        // Load workstations

        lineNumber = 0;

        while (getline(workstationFile, line))
        {
            ++lineNumber;

            if (line.empty() || line[0] == '#')
            {
                continue;
            }

            vector<string> fields = splitFields(line);

            if (fields.size() != 4)
            {
                throw invalid_argument("Incorrect number of workstation fields.");
            }

            Workstation workstation(
                fields[0],
                fields[1],
                fields[2],
                fields[3]
            );

            if (!loadedWorkstations.emplace(
                    workstation.getWorkstationID(), workstation).second)
            {
                throw invalid_argument("Duplicate workstation ID.");
            }
        }


        // Load work orders

        lineNumber = 0;

        while (getline(workOrderFile, line))
        {
            ++lineNumber;

            if (line.empty() || line[0] == '#')
            {
                continue;
            }

            vector<string> fields = splitFields(line);

            if (fields.size() != 8)
            {
                throw invalid_argument("Incorrect number of work order fields.");
            }

            WorkOrder order(
                fields[0],
                fields[1],
                parseInteger(fields[2]),
                parseInteger(fields[3]),
                fields[4],
                fields[5],
                fields[6],
                fields[7]
            );

            if (any_of(
                    loadedWorkOrders.begin(),
                    loadedWorkOrders.end(),
                    [&](const WorkOrder& existing)
                    {
                        return existing.getWorkOrderID() ==
                               order.getWorkOrderID();
                    }))
            {
                throw invalid_argument("Duplicate work order ID.");
            }

            loadedWorkOrders.push_back(order);
        }


        for (const WorkOrder& order : loadedWorkOrders)
        {
            if (loadedProducts.find(order.getProductID()) ==
                loadedProducts.end())
            {
                throw invalid_argument(
                    "Work order references a product that does not exist: " +
                    order.getWorkOrderID());
            }

            if (!order.getAssignedWorkstationID().empty() &&
                loadedWorkstations.find(order.getAssignedWorkstationID()) ==
                loadedWorkstations.end())
            {
                throw invalid_argument(
                    "Work order references a workstation that does not exist: " +
                    order.getWorkOrderID());
            }
        }
    }
    catch (const exception& error)
    {
        cerr << "Data loading error on line " << lineNumber
                  << ": " << error.what() << '\n';

        return false;
    }


    // Replaces the  existing data only after successful loading

    products = move(loadedProducts);
    workstations = move(loadedWorkstations);
    workOrders = move(loadedWorkOrders);

    rebuildPendingQueue();

    return true;
}

bool ManufacturingSystem::saveData() const
{
    try
    {
        filesystem::create_directories(dataDirectory);

        ofstream productFile(dataDirectory + "/products.txt");
        ofstream workstationFile(dataDirectory + "/workstations.txt");
        ofstream workOrderFile(dataDirectory + "/workorders.txt");

        if (!productFile || !workstationFile || !workOrderFile)
        {
            cerr << "Unable to open data files for saving.\n";
            return false;
        }


        // Save products

        for (const auto& entry : products)
        {
            const Product& product = entry.second;

            if (hasInvalidFileCharacter(product.getProductID()) ||
                hasInvalidFileCharacter(product.getProductName()) ||
                hasInvalidFileCharacter(product.getCategory()))
            {
                cerr << "A product contains an invalid file character.\n";
                return false;
            }

            productFile
                << product.getProductID() << '|'
                << product.getProductName() << '|'
                << product.getCategory() << '|'
                << product.getEstimatedProductionTimePerUnit() << '|'
                << product.getManufacturingCostPerUnit() << '\n';
        }


        // Save workstations

        for (const auto& entry : workstations)
        {
            const Workstation& workstation = entry.second;

            if (hasInvalidFileCharacter(workstation.getWorkstationID()) ||
                hasInvalidFileCharacter(workstation.getWorkstationName()) ||
                hasInvalidFileCharacter(workstation.getDepartment()))
            {
                cerr << "A workstation contains an invalid file character.\n";
                return false;
            }

            workstationFile
                << workstation.getWorkstationID() << '|'
                << workstation.getWorkstationName() << '|'
                << workstation.getDepartment() << '|'
                << workstation.getOperationalStatus() << '\n';
        }


        // Save work orders

        for (const WorkOrder& order : workOrders)
        {
            if (hasInvalidFileCharacter(order.getWorkOrderID()) ||
                hasInvalidFileCharacter(order.getProductID()) ||
                hasInvalidFileCharacter(order.getPriority()) ||
                hasInvalidFileCharacter(order.getStatus()) ||
                hasInvalidFileCharacter(order.getAssignedWorkstationID()) ||
                hasInvalidFileCharacter(order.getDueDate()))
            {
                cerr << "A work order contains an invalid file character.\n";
                return false;
            }

            workOrderFile
                << order.getWorkOrderID() << '|'
                << order.getProductID() << '|'
                << order.getQuantityOrdered() << '|'
                << order.getQuantityCompleted() << '|'
                << order.getPriority() << '|'
                << order.getStatus() << '|'
                << order.getAssignedWorkstationID() << '|'
                << order.getDueDate() << '\n';
        }

        if (!productFile || !workstationFile || !workOrderFile)
        {
            cerr << "An error occurred while writing data files.\n";
            return false;
        }
    }
    catch (const exception& error)
    {
        cerr << "File saving error: " << error.what() << '\n';
        return false;
    }

    return true;
}


// work order management

bool ManufacturingSystem::addWorkOrder(const WorkOrder& workOrder)
{
    if (findWorkOrder(workOrder.getWorkOrderID()) != nullptr)
    {
        return false;
    }

    if (findProduct(workOrder.getProductID()) == nullptr)
    {
        return false;
    }

    if (!workOrder.getAssignedWorkstationID().empty())
    {
        const Workstation* workstation =
            findWorkstation(workOrder.getAssignedWorkstationID());

        if (workstation == nullptr || !workstation->isOperational())
        {
            return false;
        }
    }

    workOrders.push_back(workOrder);

    rebuildPendingQueue();

    return true;
}


bool ManufacturingSystem::assignWorkOrder(
    const string& workOrderID,
    const string& workstationID)
{
    WorkOrder* order = nullptr;

    for (WorkOrder& current : workOrders)
    {
        if (current.getWorkOrderID() == workOrderID)
        {
            order = &current;
            break;
        }
    }

    if (order == nullptr)
    {
        return false;
    }

    const Workstation* workstation = findWorkstation(workstationID);

    if (workstation == nullptr || !workstation->isOperational())
    {
        return false;
    }

    if (!order->assignWorkstation(workstationID))
    {
        return false;
    }

    rebuildPendingQueue();

    return true;
}


bool ManufacturingSystem::updateProductionProgress(
    const string& workOrderID,
    int quantityCompleted)
{
    for (WorkOrder& order : workOrders)
    {
        if (order.getWorkOrderID() == workOrderID)
        {
            if (!order.updateProgress(quantityCompleted))
            {
                return false;
            }

            rebuildPendingQueue();

            return true;
        }
    }

    return false;
}


bool ManufacturingSystem::updateWorkOrderPriority(
    const string& workOrderID,
    const string& newPriority)
{
    for (WorkOrder& order : workOrders)
    {
        if (order.getWorkOrderID() == workOrderID)
        {
            return order.setPriority(newPriority);
        }
    }

    return false;
}


bool ManufacturingSystem::updateWorkOrderStatus(
    const string& workOrderID,
    const string& newStatus)
{
    for (WorkOrder& order : workOrders)
    {
        if (order.getWorkOrderID() == workOrderID)
        {
            if (!order.setStatus(newStatus))
            {
                return false;
            }

            rebuildPendingQueue();

            return true;
        }
    }

    return false;
}


// product management

bool ManufacturingSystem::addProduct(const Product& product)
{
    return products.emplace(product.getProductID(), product).second;
}


bool ManufacturingSystem::updateProduct(
    const string& productID,
    const string& newName,
    const string& newCategory,
    double newProductionTime,
    double newManufacturingCost)
{
    auto product = products.find(productID);

    if (product == products.end())
    {
        return false;
    }

    try
    {
        Product replacement(
            productID,
            newName,
            newCategory,
            newProductionTime,
            newManufacturingCost
        );

        product->second = replacement;
    }
    catch (const exception&)
    {
        return false;
    }

    return true;
}


bool ManufacturingSystem::removeProduct(const string& productID)
{
    auto product = products.find(productID);

    if (product == products.end())
    {
        return false;
    }

    bool isReferenced = any_of(
        workOrders.begin(),
        workOrders.end(),
        [&](const WorkOrder& order)
        {
            return order.getProductID() == productID;
        });

    if (isReferenced)
    {
        return false;
    }

    products.erase(product);

    return true;
}


// workstation management

bool ManufacturingSystem::addWorkstation(const Workstation& workstation)
{
    return workstations.emplace(
        workstation.getWorkstationID(), workstation).second;
}


bool ManufacturingSystem::updateWorkstation(
    const string& workstationID,
    const string& newName,
    const string& newDepartment,
    const string& newStatus)
{
    auto workstation = workstations.find(workstationID);

    if (workstation == workstations.end())
    {
        return false;
    }

    try
    {
        Workstation replacement(
            workstationID,
            newName,
            newDepartment,
            newStatus
        );

        workstation->second = replacement;
    }
    catch (const exception&)
    {
        return false;
    }

    return true;
}


bool ManufacturingSystem::removeWorkstation(
    const string& workstationID)
{
    auto workstation = workstations.find(workstationID);

    if (workstation == workstations.end())
    {
        return false;
    }

    bool isReferenced = any_of(
        workOrders.begin(),
        workOrders.end(),
        [&](const WorkOrder& order)
        {
            return order.getAssignedWorkstationID() == workstationID;
        });

    if (isReferenced)
    {
        return false;
    }

    workstations.erase(workstation);

    return true;
}


//search functionality

const WorkOrder* ManufacturingSystem::findWorkOrder(
    const string& workOrderID) const
{
    auto result = find_if(
        workOrders.begin(),
        workOrders.end(),
        [&](const WorkOrder& order)
        {
            return order.getWorkOrderID() == workOrderID;
        });

    if (result == workOrders.end())
    {
        return nullptr;
    }

    return &(*result);
}


const Product* ManufacturingSystem::findProduct(
    const string& productID) const
{
    auto result = products.find(productID);

    if (result == products.end())
    {
        return nullptr;
    }

    return &(result->second);
}


const Workstation* ManufacturingSystem::findWorkstation(
    const string& workstationID) const
{
    auto result = workstations.find(workstationID);

    if (result == workstations.end())
    {
        return nullptr;
    }

    return &(result->second);
}


// this sorts the work orders

vector<WorkOrder> ManufacturingSystem::getSortedWorkOrders(
    const string& sortBy) const
{
    vector<WorkOrder> sortedOrders = workOrders;

    if (sortBy == "priority")
    {
        stable_sort(
            sortedOrders.begin(),
            sortedOrders.end(),
            [](const WorkOrder& a, const WorkOrder& b)
            {
                return getPriorityRank(a.getPriority()) >
                       getPriorityRank(b.getPriority());
            });
    }
    else if (sortBy == "dueDate")
    {
        stable_sort(
            sortedOrders.begin(),
            sortedOrders.end(),
            [](const WorkOrder& a, const WorkOrder& b)
            {
                return a.getDueDate() < b.getDueDate();
            });
    }
    else if (sortBy == "quantity")
    {
        stable_sort(
            sortedOrders.begin(),
            sortedOrders.end(),
            [](const WorkOrder& a, const WorkOrder& b)
            {
                return a.getQuantityOrdered() >
                       b.getQuantityOrdered();
            });
    }
    else if (sortBy == "product")
    {
        stable_sort(
            sortedOrders.begin(),
            sortedOrders.end(),
            [](const WorkOrder& a, const WorkOrder& b)
            {
                return a.getProductID() < b.getProductID();
            });
    }
    else
    {
        stable_sort(
            sortedOrders.begin(),
            sortedOrders.end(),
            [](const WorkOrder& a, const WorkOrder& b)
            {
                return a.getWorkOrderID() < b.getWorkOrderID();
            });
    }

    return sortedOrders;
}


// FIlters

vector<WorkOrder> ManufacturingSystem::filterWorkOrders(
    const string& status,
    const string& workstationID,
    const string& productID,
    const string& priority) const
{
    vector<WorkOrder> filteredOrders;

    copy_if(
        workOrders.begin(),
        workOrders.end(),
        back_inserter(filteredOrders),
        [&](const WorkOrder& order)
        {
            return
                (status.empty() || order.getStatus() == status) &&
                (workstationID.empty() ||
                 order.getAssignedWorkstationID() == workstationID) &&
                (productID.empty() || order.getProductID() == productID) &&
                (priority.empty() || order.getPriority() == priority);
        });

    return filteredOrders;
}


//accesses the collection

const vector<WorkOrder>& ManufacturingSystem::getWorkOrders() const
{
    return workOrders;
}


const map<string, Product>& ManufacturingSystem::getProducts() const
{
    return products;
}


const map<string, Workstation>&
ManufacturingSystem::getWorkstations() const
{
    return workstations;
}


//defines statuses for the reports

bool ManufacturingSystem::isActiveStatus(const string& status) const
{
    return status == "Pending" ||
           status == "In Progress" ||
           status == "On Hold";
}


void ManufacturingSystem::displayProductionReport(ostream& output) const
{
    const vector<string> statuses =
    {
        "Pending",
        "In Progress",
        "On Hold",
        "Completed",
        "Cancelled"
    };


    // Count work orders by status

    output << "\n----------------------------------------\n";
    output << "       MANUFACTURING SUMMARY REPORT\n";
    output << "-----------------------------------------\n\n";

    output << "Total Work Orders: " << workOrders.size() << "\n\n";

    output << "WORK ORDERS BY STATUS\n";

    for (const string& status : statuses)
    {
        int count = count_if(
            workOrders.begin(),
            workOrders.end(),
            [&](const WorkOrder& order)
            {
                return order.getStatus() == status;
            });

        output << "  " << left << setw(16)
               << status << ": " << count << '\n';
    }


    // Count incomplete high-priority work orders

    int highPriorityIncomplete = count_if(
        workOrders.begin(),
        workOrders.end(),
        [&](const WorkOrder& order)
        {
            bool highPriority =
                order.getPriority() == "High" ||
                order.getPriority() == "Urgent";

            return isActiveStatus(order.getStatus()) &&
                   highPriority &&
                   order.getRemainingQuantity() > 0;
        });


    //Calculate units produced across all work orders

    int totalUnitsProduced = accumulate(
        workOrders.begin(),
        workOrders.end(),
        0,
        [](int total, const WorkOrder& order)
        {
            return total + order.getQuantityCompleted();
        });


    //Calculates units left in active work order

    int totalUnitsRemaining = accumulate(
        workOrders.begin(),
        workOrders.end(),
        0,
        [&](int total, const WorkOrder& order)
        {
            if (isActiveStatus(order.getStatus()))
            {
                return total + order.getRemainingQuantity();
            }

            return total;
        });


    //Calculates the cost estimated

    double estimatedManufacturingCost = accumulate(
        workOrders.begin(),
        workOrders.end(),
        0.0,
        [&](double total, const WorkOrder& order)
        {
            if (!isActiveStatus(order.getStatus()))
            {
                return total;
            }

            const Product* product = findProduct(order.getProductID());

            if (product == nullptr)
            {
                return total;
            }

            return total +
                (order.getQuantityOrdered() *
                 product->getManufacturingCostPerUnit());
        });


    // Calculate average

    double averageQuantity = 0.0;

    if (!workOrders.empty())
    {
        double totalOrdered = accumulate(
            workOrders.begin(),
            workOrders.end(),
            0.0,
            [](double total, const WorkOrder& order)
            {
                return total + order.getQuantityOrdered();
            });

        averageQuantity = totalOrdered / workOrders.size();
    }


    // counts the work orders by workstation

    map<string, int> activeOrdersByWorkstation;

    for (const auto& entry : workstations)
    {
        activeOrdersByWorkstation[entry.first] = 0;
    }

    int unassignedActiveOrders = 0;

    for (const WorkOrder& order : workOrders)
    {
        if (!isActiveStatus(order.getStatus()))
        {
            continue;
        }

        if (order.getAssignedWorkstationID().empty())
        {
            ++unassignedActiveOrders;
        }
        else
        {
            ++activeOrdersByWorkstation[
                order.getAssignedWorkstationID()];
        }
    }


    // displays the calculated statistics

    output << "\nPRODUCTION STATISTICS\n";

    output << "  Incomplete High-Priority Orders: "
           << highPriorityIncomplete << '\n';

    output << "  Total Units Produced: "
           << totalUnitsProduced << '\n';

    output << "  Units Remaining (Active Orders): "
           << totalUnitsRemaining << '\n';

    output << "  Average Quantity per Order: "
           << fixed << setprecision(2)
           << averageQuantity << '\n';


    output << "\nWORKSTATION ASSIGNMENTS\n";

    for (const auto& entry : activeOrdersByWorkstation)
    {
        const Workstation* workstation = findWorkstation(entry.first);

        output << "  " << entry.first;

        if (workstation != nullptr)
        {
            output << " (" << workstation->getWorkstationName() << ")";
        }

        output << ": " << entry.second << '\n';
    }

    output << "  Unassigned: " << unassignedActiveOrders << '\n';


    output << "\nMANUFACTURING COST\n";

    output << "  Estimated Cost of Active Orders: $"
           << fixed << setprecision(2)
           << estimatedManufacturingCost << '\n';

    output << "\n-------------------------------\n";
}



//exports the report
bool ManufacturingSystem::exportProductionReport(
    const string& filename) const
{
    try
    {
        filesystem::path reportPath(filename);

        if (reportPath.has_parent_path())
        {
            filesystem::create_directories(
                reportPath.parent_path());
        }

        ofstream reportFile(filename);

        if (!reportFile)
        {
            cerr << "Unable to create the report file.\n";
            return false;
        }

        displayProductionReport(reportFile);

        if (!reportFile)
        {
            cerr << "An error occurred while exporting the report.\n";
            return false;
        }
    }
    catch (const exception& error)
    {
        cerr << "Report export error: "
                  << error.what() << '\n';

        return false;
    }

    return true;
}
