# 📌 Overview
In database systems, data is stored on secondary storage (disk) rather than main memory. Since disk access is very slow compared to RAM, databases use indexing         techniques to reduce the number of disk accesses required to retrieve records.

B-Trees and B+-Trees are special tree-based data structures designed specifically for disk-based indexing. They minimize disk I/O while keeping data sorted and balanced.

# Overview of Mass-Storage Structure
  # Magnetic Disks
   ⊙ Traditional magnetic disks have the following basic structure:
      One or more platters in the form of disks covered with magnetic media. Hard disk platters are made of rigid metal, while "floppy" disks are made of more               flexible plastic.
      
   ⊙ Each platter has two working surfaces. Older hard disk drives would sometimes not use the very top or bottom surface of a stack of platters, as these surfaces         were more susceptible to potential damage.
   
   ⊙ Each working surface is divided into a number of concentric rings called tracks. The collection of all tracks that are the same distance from the edge of the          platter, ( i.e. all tracks immediately above one another in the following diagram ) is called a cylinder.
   
   ⊙ Each track is further divided into sectors, traditionally containing 512 bytes of data each, although some modern disks occasionally use larger sector sizes. (        Sectors also include a header and a trailer, including checksum information among other things. Larger sector sizes reduce the fraction of the disk consumed by        headers and trailers, but increase internal fragmentation and the amount of disk that must be marked bad in the case of errors. )
   
   ⊙ The data on a hard drive is read by read-write heads. The standard configuration ( shown below ) uses one head per surface, each on a separate arm, and                controlled  by a common arm assembly which moves all heads simultaneously from one cylinder to another. ( Other configurations, including independent read-            write heads, may speed up disk access, but involve serious technical difficulties. )
   
   ⊙ The storage capacity of a traditional disk drive is equal to the number of heads ( i.e. the number of working surfaces ), times the number of tracks per               surface, times the number of sectors per track, times the number of bytes per sector. A particular physical block of data is specified by providing the head-          sector-cylinder number at which it is located.
   
  ![Alt text](https://www.cs.uic.edu/~jbell/CourseNotes/OperatingSystems/images/Chapter10/10_01_DiskMechanism.jpg)

# Indexing
  Indexing in SQL is a technique used to speed up data retrieval operations (SELECT, WHERE, JOIN, ORDER BY) by creating a separate, sorted data structure that        points to the actual data rows in a table. It is analogous to a book's index, which allows a reader to jump directly to relevant pages instead of reading the       entire book.
  
- How Indexing Works:
    Without an index, the database management system (DBMS) performs a full table scan, checking every single row to find a match, which is slow for large tables       (O(n) time complexity).
  
    With an index, the DBMS uses an efficient data structure, commonly a B-tree, which stores the values from the indexed column(s) in a sorted order along with        pointers to the physical location of the full record on the disk. This allows the database to quickly narrow down the search (O(log n) time complexity) and         access only the relevant data, significantly reducing disk I/O.
  
![Alt text](https://media.geeksforgeeks.org/wp-content/uploads/20240306162155/Primmary-Index.jpg)

# Multilevel indexing
  Multilevel indexing in SQL is an indexing strategy used to manage extremely large indexes by creating a hierarchical, tree-like structure (typically using B-         trees or B+ trees). This approach reduces the number of disk accesses required to find a record, significantly speeding up query performance when a single-         level index is too large to fit entirely in main memory. 
  - Why It's Used
    In large databases, a single index file might contain millions of entries and occupy numerous disk blocks. Searching this large index would still involve many      slow disk I/O operations. Multilevel indexing solves this problem by: 
    - Reducing Disk I/O:
      The index itself is broken down into smaller, manageable blocks. Higher-level index blocks, which are much smaller, can be kept in main          memory,             eliminating the need for disk reads for those levels.
  - Improving Search Speed:
      The hierarchical structure allows the database management system (DBMS) to quickly navigate through the top-level index to find the             correct block       in the next level, and so on, until the pointer to the actual data is located. This minimizes the search space at each step.

  ![Alt text](https://media.geeksforgeeks.org/wp-content/uploads/20230620132852/ezgifcom-gif-maker.jpg)

# M-way search trees
   - Binary Search and m-way Search as Algorithms
     Binary Search:
         This algorithm finds an item in a sorted list by repeatedly dividing the search interval in half. It has a time complexity of O(log n) and is very efficient        for large datasets when data is already in memory and sorted.
      M-way Search:
       This is a generalization of the binary search concept, where a node can have more than two children and multiple keys. The number of children is denoted by         'm'. Searching in an m-way tree involves comparing the target value with the keys in the current node to decide which of the 'm' sub-trees to traverse. 
  - Their Role in SQL Databases
    SQL database engines use these search principles, most notably through B-trees (a specific type of balanced m-way search tree), for index lookups.
      Efficiency:
        The primary reason for using m-way search trees in databases is to minimize the number of disk I/O operations. By storing multiple keys and pointers in a           single "disk block" (an efficient unit of disk reading/writing), more information is retrieved with each read operation, making searches faster than a pure         binary tree (which would require more disk reads).
    Indexing:
        When you create an index on a column in SQL, the database engine builds a B-tree (or a variation) in the background. When a query uses that indexed column          in a WHERE clause, the engine traverses the B-tree using the logic of an m-way search to quickly find the physical location of the requested data, avoiding         a slow full table scan (O(n) complexity). 

       ![Alt text](https://miro.medium.com/v2/resize:fit:744/0*Ol_j83LNDWMQkdnw.gif)

# B, B+ trees (insertion, deletion)
🌳 B-Tree
  What Is a B-Tree?
   - A B-Tree is a balanced, multi-way search tree designed to work efficiently with disk storage.
      Key Characteristics
      
      Each node can have multiple keys and children
     
      Keys and data pointers may appear in both internal and leaf nodes
     
      All leaf nodes are at the same level
     
      Tree height remains small due to high fan-out
      
  - Why B-Trees Work Well on Disk
    
      Each node is sized to match a disk block
    
      One disk read retrieves many keys
    
      Fewer levels → fewer disk I/O operations
  
🍃 B+-Tree
  What Is a B+-Tree?
  
   - A B+-Tree is an optimized version of the B-Tree, designed specifically for database indexing.
     
   Key Differences from B-Tree
    
  Internal nodes store only keys
  
  All actual data pointers are stored at the leaf level
  
  Leaf nodes are linked together
  
  This structure allows both efficient search and efficient sequential access.

   ![Alt text](https://i.ytimg.com/vi/JWSObwhGGxY/maxresdefault.jpg)

   ![Alt text](https://iq.opengenus.org/content/images/2018/06/B--inser.jpg.png)
