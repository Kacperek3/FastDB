# FastDB - Custom Database Engine

A fast, custom-built database engine written from scratch in C. Right now, it operates as a solid, B+ Tree-based storage engine. The ultimate goal is to evolve it into a full client-server database system.

---

## Current Features (Storage Engine)

The core data storage and indexing layers are fully operational:

* **B+ Tree Indexing:** The heart of the database. It automatically balances itself—handling node splits, merges, and borrowing—whenever you add, update, or delete records.
* **Disk Manager:** Reads and writes data in fixed-size blocks (pages), mimicking how real-world databases interact with the file system.
* **Buffer Manager (RAM):** A smart memory cache that speeds up operations. It keeps frequently used pages in RAM and only saves modified ("dirty") pages back to the disk.

---

## What's Next (Roadmap)

This engine is the foundation for a much bigger project. Here is what is coming next:

1. **SQL-like Query Parser:** Moving away from basic CLI commands to parsing real, structured queries using tools like `Flex` and `Bison`.
2. **Network Layer (TCP Sockets):** Turning the database into a standalone server that apps (written in Python, Node.js, etc.) can connect to over the network.
3. **Tables and Metadata:** Upgrading from basic integer key-value pairs to supporting multiple tables and complex data types (strings, floats) within a single database file.


---

## Tree Visualization

You can inspect the internal structure of the B+ Tree at any time using the `PRINT` command. This is incredibly useful for debugging and understanding how the engine balances nodes (splits and merges) under the hood.

![B+ Tree Terminal Output](assets/screens/btreeVis.png)

*Example output showing an internal root node pointing to its connected leaf nodes.*


---

## Documentation & Deep Dive

For a detailed look into the theoretical foundations, architecture, and performance analysis of this B+ Tree implementation, please refer to the project report located at:

`docs/sprawozdanie.pdf`

*Note: The comprehensive documentation is currently available only in Polish.*

---

## How to Build and Run

This project uses a simple `Makefile`. Make sure you have `gcc` and `make` installed on your system.

**To compile the engine:**
```bash
git clone https://github.com/Kacperek3/FastDB.git
cd FastDB

make
./database
```