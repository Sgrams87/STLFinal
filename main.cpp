#include "ManufacturingSystem.h"
#include "Utilities.h"
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <limits>
#include <stdexcept>
#include <cmath>
#include <cctype>

using namespace std;
// I tried to be very thorough with my main.cpp so that every required feature was implemented well. I also tried my best to not overcrowd the screen for
// the user because there is a lot of functionality in here and I didn't want the interface to be confusing at all. I did consult ChatGPT to try and
// Help with that issue hence all of the "--------------------" throughout the menus
namespace
{
    const vector<string> priorities =
    {
        "Low",
        "Medium",
        "High",
        "Urgent"
    };

    const vector<string> workOrderStatuses =
    {
        "Pending",
        "In Progress",
        "On Hold",
        "Completed",
        "Cancelled"
    };


    // I chose to use readLine to allow the app to read spaces or invalid inputs
    string readLine(const string& prompt)
    {
        cout << prompt;

        string value;

        if (!getline(cin, value))
        {
            throw runtime_error("Input stream closed.");
        }

        return value;
    }

	// Includes validation for an empty input
    string readRequiredText(const string& prompt)
    {
        while (true)
        {
            string value = readLine(prompt);
	
            if (value.find_first_not_of(" \t") != string::npos)
            {
                return value;
            }

            cout << "Input cannot be empty. Please try again.\n";
        }
    }


    string readOptionalText(const string& prompt)
    {
        return readLine(prompt);
    }


    int readInteger(const string& prompt, int minimum, int maximum)
    {
        while (true)
        {
            string input = readLine(prompt);

            istringstream stream(input);
            int value;
            char extra;

            if (stream >> value && !(stream >> extra) &&
                value >= minimum && value <= maximum)
            {
                return value;
            }

            cout << "Please enter a valid number between "
                 << minimum << " and " << maximum << ".\n";
        }
    }


    double readDecimal(const string& prompt, double minimum)
    {
        while (true)
        {
            string input = readLine(prompt);

            istringstream stream(input);
            double value;
            char extra;

            if (stream >> value && !(stream >> extra) &&
                isfinite(value) && value >= minimum)
            {
                return value;
            }

            cout << "Please enter a valid number greater than or equal to "
                 << minimum << ".\n";
        }
    }


    // This uses the YYYY-MM-DD format and make sure the date actually exists
    // I also used ChatGPT to calculate leap years and the exact days in each month
    bool isValidDate(const string& date)
    {
        if (date.length() != 10 ||
            date[4] != '-' ||
            date[7] != '-')
        {
            return false;
        }

        for (size_t i = 0; i < date.length(); ++i)
        {
            if (i != 4 && i != 7 && !isdigit(date[i]))
            {
                return false;
            }
        }

        int year = stoi(date.substr(0, 4));
        int month = stoi(date.substr(5, 2));
        int day = stoi(date.substr(8, 2));

        if (year < 1 || month < 1 || month > 12)
        {
            return false;
        }

        vector<int> daysInMonth =
        {
            31, 28, 31, 30, 31, 30,
            31, 31, 30, 31, 30, 31
        };
	
        bool leapYear =
            (year % 400 == 0) ||
            (year % 4 == 0 && year % 100 != 0);

        if (leapYear)
        {
            daysInMonth[1] = 29;
        }

        return day >= 1 && day <= daysInMonth[month - 1];
    }


    string readDate(const string& prompt)
    {
        while (true)
        {
            string date = readRequiredText(prompt);

            if (isValidDate(date))
            {
                return date;
            }

            cout << "Invalid date. Please use YYYY-MM-DD.\n";
        }
    }


    string selectOption(const string& heading,
                        const vector<string>& options)
    {
        cout << "\n" << heading << '\n';

        for (size_t i = 0; i < options.size(); ++i)
        {
            cout << "  " << i + 1 << ". " << options[i] << '\n';
        }

        int choice = readInteger(
            "Select an option: ",
            1,
            static_cast<int>(options.size())
        );

        return options[choice - 1];
    }


    string selectOptionalOption(const string& heading,
                                const vector<string>& options)
    {
        while (true)
        {
            cout << "\n" << heading << '\n';

            for (const string& option : options)
            {
                cout << "  " << option << '\n';
            }

            cout << "  Press Enter to include all.\n";

            string choice = readOptionalText("Selection: ");

            if (choice.empty())
            {
                return "";
            }

            for (const string& option : options)
            {
                if (choice == option)
                {
                    return choice;
                }
            }

            cout << "Invalid selection. Please try again.\n";
        }
    }
    

// I added this feature because I like being able to press enter between inputs to not overcrowd the display for the user
// It also simplified the inputs for me later on because I could just call pauseScreen whenever I need to get another line from the user
    void pauseScreen()
    {
        cout << "\nPress Enter to continue...";
        string input;
        getline(cin, input);
    }


    // I made sure to call saveChanges immedaitely after successful changes to prevent loss of data
    void saveChanges(const ManufacturingSystem& system)
    {
        if (!system.saveData())
        {
            cout << "Warning: Changes could not be saved.\n";
        }
        else
        {
            cout << "Changes saved successfully.\n";
        }
    }


    // Displays all the work orders but maintains thier oreder
    void viewWorkOrders(const ManufacturingSystem& system)
    {
        cout << "\n------------ WORK ORDERS ------------\n\n";

        if (system.getWorkOrders().empty())
        {
            cout << "No work orders found.\n";
            return;
        }

        for (const WorkOrder& order : system.getWorkOrders())
        {
            displayRecord(order);
        }
    }


    // Create a new pending work order for an existing product
    void createWorkOrder(ManufacturingSystem& system)
    {
        cout << "\n---------- CREATE WORK ORDER ----------\n";

        string workOrderID = readRequiredText("Work Order ID: ");
        string productID = readRequiredText("Product ID: ");

        const Product* product = system.findProduct(productID);

        if (product == nullptr)
        {
            cout << "Error: That product does not exist.\n";
            return;
        }

        cout << "\nSelected product: "
             << product->getProductName() << '\n';

        int quantity = readInteger(
            "Quantity ordered: ",
            1,
            numeric_limits<int>::max()
        );

        string priority = selectOption(
            "Select priority:",
            priorities
        );

        string dueDate = readDate(
            "Due date (YYYY-MM-DD): "
        );

        try
        {
            WorkOrder newOrder(
                workOrderID,
                productID,
                quantity,
                priority,
                dueDate
            );

            if (system.addWorkOrder(newOrder))
            {
                cout << "\nWork order created successfully!\n";
                saveChanges(system);
            }
            else
            {
                cout << "\nUnable to create work order. "
                     << "The ID may already exist.\n";
            }
        }
        catch (const exception& error)
        {
            cout << "\nUnable to create work order: "
                 << error.what() << '\n';
        }
    }


    // searches and displays a work order using its ID
    void searchWorkOrder(const ManufacturingSystem& system)
    {
        cout << "\n---------- SEARCH WORK ORDERS ----------\n";

        string workOrderID = readRequiredText("Enter Work Order ID: ");

        const WorkOrder* order = system.findWorkOrder(workOrderID);

        if (order == nullptr)
        {
            cout << "No work order found with that ID.\n";
            return;
        }

        cout << "\nWork order found:\n\n";
        displayRecord(*order);
    }
    


    // I made this function to display the available workstations and assign an order to one, but it also checks that the work station is availible first
    void assignWorkOrder(ManufacturingSystem& system)
    {
        cout << "\n---------- ASSIGN WORK ORDER ----------\n";

        string workOrderID = readRequiredText("Work Order ID: ");

        const WorkOrder* order = system.findWorkOrder(workOrderID);

        if (order == nullptr)
        {
            cout << "Work order not found.\n";
            return;
        }

        cout << "\nSelected work order:\n";
        displayRecord(*order);

        cout << "\nAvailable workstations:\n\n";

        for (const auto& entry : system.getWorkstations())
        {
            displayRecord(entry.second);
        }

        string workstationID = readRequiredText(
            "\nEnter Workstation ID: "
        );

        if (system.assignWorkOrder(workOrderID, workstationID))
        {
            cout << "\nWorkstation assigned successfully!\n";
            saveChanges(system);
        }
        else
        {
            cout << "\nAssignment failed. Verify the work order, "
                 << "workstation, and operational status.\n";
        }
    }


    void updateProductionProgress(ManufacturingSystem& system)
    {
        cout << "\n---------- UPDATE PRODUCTION PROGRESS ----------\n";

        string workOrderID = readRequiredText("Work Order ID: ");

        const WorkOrder* order = system.findWorkOrder(workOrderID);

        if (order == nullptr)
        {
            cout << "Work order not found.\n";
            return;
        }

        cout << "\nCurrent production information:\n";
        displayRecord(*order);

        cout << "\nEnter the new total quantity completed.\n";

        int completed = readInteger(
            "Quantity completed: ",
            0,
            order->getQuantityOrdered()
        );

        if (system.updateProductionProgress(workOrderID, completed))
        {
            cout << "\nProduction progress updated successfully.\n";

            const WorkOrder* updatedOrder =
                system.findWorkOrder(workOrderID);

            if (updatedOrder != nullptr)
            {
                displayRecord(*updatedOrder);
            }
            
            saveChanges(system);
        }
        else
        {
            cout << "\nUnable to update production progress. "
                 << "Check the assignment and work order status.\n";
        }
    }


    // Change the priority of an existing work order
    void changeWorkOrderPriority(ManufacturingSystem& system)
    {
        cout << "\n---------- CHANGE WORK ORDER PRIORITY ----------\n";

        string workOrderID = readRequiredText("Work Order ID: ");

        if (system.findWorkOrder(workOrderID) == nullptr)
        {
            cout << "Work order not found.\n";
            return;
        }

        string priority = selectOption(
            "Select new priority:",
            priorities
        );

        if (system.updateWorkOrderPriority(workOrderID, priority))
        {
            cout << "Priority updated successfully.\n";
            saveChanges(system);
        }
        else
        {
            cout << "Priority could not be changed. "
                 << "Completed and cancelled orders cannot be modified.\n";
        }
    }


    // Change work order status
    void changeWorkOrderStatus(ManufacturingSystem& system)
    {
        cout << "\n---------- CHANGE WORK ORDER STATUS ----------\n";

        string workOrderID = readRequiredText("Work Order ID: ");

        const WorkOrder* order = system.findWorkOrder(workOrderID);

        if (order == nullptr)
        {
            cout << "Work order not found.\n";
            return;
        }

        cout << "Current status: " << order->getStatus() << '\n';

        string status = selectOption(
            "Select new status:",
            workOrderStatuses
        );

        if (system.updateWorkOrderStatus(workOrderID, status))
        {
            cout << "Status updated successfully.\n";
            saveChanges(system);
        }
        else
        {
            cout << "Status could not be changed. "
                 << "Check the production requirements and current status.\n";
        }
    }


    // This displays a temporary sorted copy without rearanging the original records 
    void sortWorkOrders(const ManufacturingSystem& system)
    {
        cout << "\n---------- SORT WORK ORDERS ----------\n";

        vector<string> sortOptions =
        {
            "priority",
            "dueDate",
            "quantity",
            "product",
            "workOrderID"
        };

        cout << "1. Priority\n";
        cout << "2. Due Date\n";
        cout << "3. Quantity Ordered\n";
        cout << "4. Product ID\n";
        cout << "5. Work Order ID\n";

        int choice = readInteger("Select sorting method: ", 1, 5);

        string sortBy = sortOptions[choice - 1];

        vector<WorkOrder> sortedOrders =
            system.getSortedWorkOrders(sortBy);

        cout << "\nSorted work orders:\n\n";

        for (const WorkOrder& order : sortedOrders)
        {
            displayRecord(order);
        }
    }


    // I wanted to make the filtering thorough for the user so I allowed for the user to filter through each option or press enter  
    // to show all instead
    void filterWorkOrders(const ManufacturingSystem& system)
    {
        cout << "\n---------- FILTER WORK ORDERS ---------\n";

        string status = selectOptionalOption(
            "Filter by status:",
            workOrderStatuses
        );

        string priority = selectOptionalOption(
            "Filter by priority:",
            priorities
        );

        string productID = readOptionalText(
            "Product ID (Enter for all): "
        );

        string workstationID = readOptionalText(
            "Workstation ID (Enter for all): "
        );

        vector<WorkOrder> filteredOrders =
            system.filterWorkOrders(
                status,
                workstationID,
                productID,
                priority
            );

        cout << "\nMatching work orders: "
             << filteredOrders.size() << "\n\n";

        if (filteredOrders.empty())
        {
            cout << "No work orders matched your filters.\n";
            return;
        }

        for (const WorkOrder& order : filteredOrders)
        {
            displayRecord(order);
        }
    }

	
	//I made a seperate menu for the work orders specifically so I didn't have to crowd the screen with so many options
    void workOrderMenu(ManufacturingSystem& system)
    {
        bool running = true;

        while (running)
        {
            cout << "\n----------------------------------------\n";
            cout << "         WORK ORDER MANAGEMENT\n";
            cout << "-----------------------------------------\n";
            cout << "1. View All Work Orders\n";
            cout << "2. Create Work Order\n";
            cout << "3. Search Work Orders\n";
            cout << "4. Assign Work Order\n";
            cout << "5. Update Production Progress\n";
            cout << "6. Change Work Order Priority\n";
            cout << "7. Change Work Order Status\n";
            cout << "8. Sort Work Orders\n";
            cout << "9. Filter Work Orders\n";
            cout << "0. Return to Main Menu\n";

            int choice = readInteger("Select an option: ", 0, 9);
//Again I made sure to call pauseScreen in each case so the user isn't overwhelmed (hopefully)  
            switch (choice)
            {
                case 1:
                    viewWorkOrders(system);
                    pauseScreen();
                    break;

                case 2:
                    createWorkOrder(system);
                    pauseScreen();
                    break;

                case 3:
                    searchWorkOrder(system);
                    pauseScreen();
                    break;

                case 4:
                    assignWorkOrder(system);
                    pauseScreen();
                    break;

                case 5:
                    updateProductionProgress(system);
                    pauseScreen();
                    break;

                case 6:
                    changeWorkOrderPriority(system);
                    pauseScreen();
                    break;

                case 7:
                    changeWorkOrderStatus(system);
                    pauseScreen();
                    break;

                case 8:
                    sortWorkOrders(system);
                    pauseScreen();
                    break;

                case 9:
                    filterWorkOrders(system);
                    pauseScreen();
                    break;

                case 0:
                    running = false;
                    break;
            }
        }
    }


    // Displays the products stored in the product ID map
    void productMenu(const ManufacturingSystem& system)
    {
        cout << "\n---------- PRODUCT MANAGEMENT ----------\n\n";

        if (system.getProducts().empty())
        {
            cout << "No products found.\n";
            return;
        }

        for (const auto& entry : system.getProducts())
        {
            displayRecord(entry.second);
        }

        pauseScreen();
    }


    // Displays workstation details, including whether each station is available which is important for assigning work to it
    void workstationMenu(const ManufacturingSystem& system)
    {
        cout << "\n---------- WORKSTATION MANAGEMENT ----------\n\n";

        if (system.getWorkstations().empty())
        {
            cout << "No workstations found.\n";
            return;
        }

        for (const auto& entry : system.getWorkstations())
        {
            displayRecord(entry.second);
        }

        pauseScreen();
    }


    // Provide access to the production statistics and the exported report.
    void reportMenu(const ManufacturingSystem& system)
    {
        cout << "\n---------- PRODUCTION REPORTS ----------\n";

        cout << "1. Display Production Summary\n";
        cout << "2. Export Production Report\n";
        cout << "0. Return to Main Menu\n";

        int choice = readInteger("Select an option: ", 0, 2);

        switch (choice)
        {
            case 1:
                system.displayProductionReport(cout);
                pauseScreen();
                break;

            case 2:
                if (system.exportProductionReport(
                        "reports/production_summary.txt"))
                {
                    cout << "Report exported successfully.\n";
                }
                else
                {
                    cout << "Unable to export the report.\n";
                }

                pauseScreen();
                break;

            case 0:
                break;
        }
    }


    // Shows the pending queue
    void dataManagementMenu(const ManufacturingSystem& system)
    {
        cout << "\n---------- DATA MANAGEMENT ---------\n";

        cout << "1. Save All Data\n";
        cout << "2. View Pending Work Order Queue\n";
        cout << "0. Return to Main Menu\n";

        int choice = readInteger("Select an option: ", 0, 2);

        switch (choice)
        {
            case 1:
                saveChanges(system);
                pauseScreen();
                break;

            case 2:
            {
                cout << "\nUnassigned Pending Work Orders: "
                     << system.getPendingWorkOrderCount() << '\n';

                const WorkOrder* nextOrder =
                    system.getNextPendingWorkOrder();

                if (nextOrder == nullptr)
                {
                    cout << "There are no pending work orders awaiting assignment.\n";
                }
                else
                {
                    cout << "\nNext work order awaiting assignment:\n";
                    displayRecord(*nextOrder);
                }

                pauseScreen();
                break;
            }

            case 0:
                break;
        }
    }
}

// Finally I put the main menu at the very bottom
int main()
{
    try
    {
        ManufacturingSystem system;

        cout << "\n---------------------------------------\n";
        cout << "              FORGETRACK\n";
        cout << "       Manufacturing Management\n";
        cout << "----------------------------------------\n";

        cout << "\nLoading manufacturing data...\n";

        if (!system.loadData())
        {
            cerr << "\nUnable to initialize the application data.\n";
            return 1;
        }

        cout << "Data loaded successfully!\n";

        bool running = true;

        while (running)
        {
            cout << "\n----------------------------------------\n";
            cout << "              FORGETRACK\n";
            cout << "       Manufacturing Management\n";
            cout << "----------------------------------------\n";
            cout << "1. Work Order Management\n";
            cout << "2. Product Management\n";
            cout << "3. Workstation Management\n";
            cout << "4. Production Reports\n";
            cout << "5. Data Management\n";
            cout << "0. Exit\n";

            int choice = readInteger("Select an option: ", 0, 5);

            switch (choice)
            {
                case 1:
                    workOrderMenu(system);
                    break;

                case 2:
                    productMenu(system);
                    break;

                case 3:
                    workstationMenu(system);
                    break;

                case 4:
                    reportMenu(system);
                    break;

                case 5:
                    dataManagementMenu(system);
                    break;

                case 0:
                    if (system.saveData())
                    {
                        cout << "\nAll data saved successfully.\n";
                    }
                    else
                    {
                        cout << "\nWarning: Unable to save all data.\n";
                    }

                    cout << "Thank you for using ForgeTrack!\n";
                    running = false;
                    break;
            }
        }
    }
    catch (const exception& error)
    {
        cerr << "\nApplication error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
