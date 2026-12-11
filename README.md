# ForgeTrack
### Manufacturing Operations Management System

## Project Overview

ForgeTrack is a console-based Manufacturing Work Order Management System developed in C++ for a manufacturing environment.

The application is designed to help production managers organize manufacturing requests, track production progress, assign workstations, and monitor manufacturing operations.

Traditional manufacturing environments often rely on spreadsheets and handwritten production schedules to manage work orders. ForgeTrack provides a centralized system for managing production information, maintaining relationships between records, and generating reports that help managers evaluate manufacturing performance.

The application uses object-oriented programming, the C++ Standard Template Library (STL), and file input/output to provide a structured and persistent manufacturing management solution.

## Application Features

### Work Order Management
- Create new work orders for existing products.
- View all existing work orders and their production progress.
- Search for work orders using their unique identifiers.
- Assign work orders to operational workstations.
- Update production quantities and track completion.
- Change work order priorities and statuses.
- Sort work orders by priority, due date, quantity, product, or ID.
- Filter work orders by status, workstation, product, or priority.
- Maintain completed and cancelled work orders for historical reporting.

### Product Information
- View registered products and their manufacturing information.
- Access product categories, estimated production times, and manufacturing costs.
- Associate work orders with existing products.

### Workstation Information
- View registered manufacturing workstations.
- Display workstation names, departments, and operational statuses.
- Prevent work orders from being assigned to unavailable or maintenance workstations.

### Production Reports
ForgeTrack calculates and displays manufacturing statistics, including:

- Total number of work orders.
- Work orders grouped by status.
- Incomplete high-priority work orders.
- Total units produced.
- Total remaining units across active work orders.
- Active work orders assigned to each workstation.
- Estimated manufacturing costs of active work orders.
- Average quantity ordered per work order.

Reports can also be exported to a separate text file for external review.

### Data Persistence
- Load existing manufacturing records when the application starts.
- Save new and modified records to external text files.
- Preserve application data between sessions.
- Maintain relationships between work orders, products, and workstations.

### Programming Concepts
- Object-Oriented Programming (OOP)
- Encapsulation and data abstraction
- Constructors, getters, and setters
- Classes and objects
- Const correctness
- Exception handling
- Function templates
- File input and output
- Input validation

### Standard Template Library (STL)

ForgeTrack utilizes several STL containers and algorithms to organize and process manufacturing information.

**STL Containers**

| Container | Application Usage |
|---|---|
| `vector` | Stores and organizes work orders |
| `map` | Associates product and workstation IDs with their respective objects |
| `queue` | Tracks unassigned pending work orders |

**STL Algorithms**

| Algorithm | Application Usage |
|---|---|
| `find_if` | Searches for work orders by ID |
| `stable_sort` | Sorts work orders by selected criteria |
| `count_if` | Calculates work order statistics |
| `accumulate` | Calculates production totals and manufacturing costs |
| `copy_if` | Filters work orders into separate collections |
| `any_of` | Checks collections for matching conditions |

The application includes initial sample data consisting of eight products, five workstations, and fifteen work orders.

## Compilation and Usage

### Requirements

- Fedora Linux or another compatible Linux distribution.
- GNU Compiler Collection (GCC) with C++17 support.
- Standard C++ library and filesystem support.

### Compilation

Open a terminal and navigate to the ForgeTrack project directory.

You can compile the application using:

```bash
g++ -std=c++17 *.cpp -o ForgeTrack
```

### Running the Application

Execute the compiled application:

```bash
./ForgeTrack
```

### Important Notes

- The application loads existing records automatically.
- Changes are saved to the corresponding data files.
- Generated production reports are stored in the `reports/` directory.

## Data Structure and Algorithm Decisions

The application uses different STL containers based on the requirements of each collection.

**Vector – Work Orders**

A vector stores work order objects because the application frequently traverses, searches, filters, and sorts the collection. Vectors also provide efficient indexed access and work naturally with STL algorithms.

**Map – Products and Workstations**

Maps associate unique identifiers with their corresponding records. This provides an organized key-value relationship and efficient lookup using product and workstation IDs. The map also prevents duplicate keys.

**Queue – Pending Work Orders**

A queue tracks unassigned pending work order IDs using a first-in, first-out approach. This provides a simple way to identify which production requests have been waiting for workstation assignment.

**STL Algorithms**

STL algorithms are used throughout the application to reduce unnecessary manual iteration and provide reusable collection-processing functionality.

- `find_if` searches work orders without requiring a custom searching algorithm.
- `stable_sort` organizes work orders while maintaining the relative order of equivalent elements.
- `count_if` calculates statistics based on specific conditions.
- `accumulate` calculates production totals and manufacturing costs.
- `copy_if` creates filtered collections without modifying the original work order collection.

## Business Rules

ForgeTrack enforces several manufacturing business rules to maintain consistent application data.

- Every work order must have a unique identifier.
- Work orders must reference an existing product.
- Ordered quantities must be greater than zero.
- Completed quantities cannot exceed ordered quantities.
- Production requires an assigned workstation.
- Work orders cannot be assigned to workstations that are unavailable or undergoing maintenance.
- A work order cannot be completed until all requested units have been produced.
- Completed and cancelled work orders cannot have their production progress modified.
- Completed and cancelled work orders remain available for historical reporting.

## Author

Developed as a C++ Data Structures and Algorithms final project.

**Project:** ForgeTrack  
**Language:** C++  
**Environment:** Fedora Linux  
**Standard:** C++17
