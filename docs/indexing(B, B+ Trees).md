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

