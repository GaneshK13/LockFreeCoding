#include <sys/mman.h>
#include <cstring>
#include <cstddef>
#include <stdexcept>

void prefault_and_lock(void* region, std::size_t bytes)
{
	std::memset(region, 0, bytes);	// Prefaulting the Memory
	if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0)	// Locking the Memory
		throw std::runtime_error("mlockall failed: insufficient priviledges or ulimit too low");
}

/*

This C++ function ensures that a specific block of memory is immediately allocated in physical RAM and prevents the operating system from swapping it out to disk.
Prefaulting and memory locking are critical techniques used in real-time computing, high-frequency trading, and embedded systems to eliminate page faults, which introduce unpredictable latency (jitter).

Prefaulting the Memory (std::memset)
	Modern operating systems use a technique called lazy allocation (or demand paging). When you allocate memory using malloc or new, the OS only allocates virtual memory address space. Physical RAM pages are not actually assigned until the program writes to or reads from that memory.
	The first time you access the memory, a page fault occurs. The CPU pauses your program, hands control to the OS kernel to find a physical page of RAM, maps it to the virtual address, and then resumes your program. This introduces a significant latency spike.
	• What memset does here: By writing zeros across the entire memory region, it forces the CPU to trigger those page faults upfront.
	• The Result: The entire block of memory is guaranteed to be mapped to physical RAM before your time-critical application logic begins. This process is called "prefaulting" or "warming" the memory.

Locking the Memory (mlockall)
	Even after memory is mapped to RAM, the OS kernel can steal those physical pages and write them to the swap space (hard drive/SSD) if the system runs low on memory or if the pages haven't been used recently. If your real-time application suddenly needs that memory, it must wait for the OS to read it back from the slow disk.
	mlockall() disables this behavior for the entire process.
	It uses a bitwise OR of two flags:
		• MCL_CURRENT: Locks all pages currently mapped into the process's address space (including the code, data, stack, and the region you just initialized).
		• MCL_FUTURE: Tells the OS to automatically lock any future memory allocations (e.g., via malloc, new, or stack growth) as soon as they are mapped.

Common Failure Reasons
	For mlockall to succeed, the environment must meet specific criteria:
		1. Insufficient Privileges:
			In most Linux environments, locking memory requires the CAP_SYS_RESOURCE capability. Typically, only the root user or processes explicitly granted this capability can call it.
		2. ulimit Restriction:
			Operating systems limit how much memory an unprivileged user can lock to prevent a rogue program from starving the OS of RAM. You can check this limit in Linux using ulimit -l. If it is set too low (e.g., the default 64 KB on older systems), mlockall will fail.
			
A Critical Warning Regarding Optimization
	Compilers are highly aggressive. If the compiler detects that you memset a region to 0, but never actually read those zeros before overwriting them later in your program, it may completely optimize away (delete) the std::memset line.
	If it gets optimized away, your memory will not be prefaulted. To fix this, you should use a volatile pointer to force the compiler to execute the write:
		
		// A safer way to ensure the compiler doesn't optimize the write away
		volatile char* p = static_cast<volatile char*>(region);
		for (std::size_t i = 0; i < bytes; ++i)
			p[i] = 0;

*/