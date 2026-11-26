
#include <WinSock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <Windows.h>

#pragma comment(lib, "Ws2_32.lib")
#pragma comment(lib, "User32.lib")
#pragma comment(lib, "iphlpapi.lib")

struct pc_info
	{
		char *Key;
		char *Ip;
		char *MAC;
		char *Model;
	};


struct pc_info getpcinfo()
{
    // Make Data structure for ip and PC info

	struct pc_info pc = {0};
       char computer_name[MAX_COMPUTERNAME_LENGTH + 1];
	DWORD size = sizeof(computer_name);
	if (GetComputerNameA(computer_name, &size))
	{
    	pc.Model = computer_name;
	}
	char mac[18];

	IP_ADAPTER_INFO adapter[16];
	DWORD size2 = sizeof(adapter);

	if (GetAdaptersInfo(adapter, &size2) == NO_ERROR)
	{
  	  snprintf(mac, sizeof(mac),
    	    "%02X:%02X:%02X:%02X:%02X:%02X",
     	adapter[0].Address[0],
    	adapter[0].Address[1],
    	 adapter[0].Address[2],
     	adapter[0].Address[3],
      	adapter[0].Address[4],
      	adapter[0].Address[5]);

   	 	pc.MAC = mac;
	}

    return (pc);
}