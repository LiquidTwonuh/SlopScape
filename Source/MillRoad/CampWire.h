#pragma once
#include "CoreMinimal.h"

// One guest on a trusted LAN. Call Tick even while a local menu is open.
// Host/Join start a session. Only Connected permits gameplay messages.
class FCampWire {
public:
 FCampWire();
 ~FCampWire();
 bool Host(int32 Port);
 bool Join(const FString& Address,int32 Port);
 void Tick(float D);
 bool Send(const TArray<uint8>& Payload);
 bool Receive(TArray<uint8>& Payload);
 // Close the current peer while retaining a host's listening sockets.
 void DropPeer(const TCHAR* Reason);
 void Close();
 bool Connected() const;
 bool Hosting() const;
 bool Busy() const;
 FString Status() const;
 FString LocalIP() const;
private:
 struct FLink;
 TUniquePtr<FLink> Link;
};
