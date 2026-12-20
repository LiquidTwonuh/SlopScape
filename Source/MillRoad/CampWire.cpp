#include "CampWire.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

namespace {
constexpr uint32 Loopback=0x7f000001;
constexpr uint32 Hello=0x4d520200; // MR, protocol version 2 (target pings), role
constexpr int32 MaxFrame=64*1024, MaxBytes=4*MaxFrame;
constexpr double ConnectLimit=10., QuietLimit=15.;

bool LocalAddress(uint32 IP){
 return IP==Loopback||(IP>>24)==10||(IP>>20)==0xac1||(IP>>16)==0xc0a8;
}

// Numeric private IPv4 only. Never resolve user input through DNS.
bool ReadIP(const FString& Text,uint32& IP){
 IP=0;
 TArray<FString> Parts;
 if(Text.Len()>32||Text.TrimStartAndEnd().ParseIntoArray(Parts,TEXT("."),false)!=4)return false;
 for(const FString& Part:Parts){
  if(Part.IsEmpty()||Part.Len()>3)return false;
  uint32 Value=0;
  for(TCHAR Ch:Part){
   if(Ch<'0'||Ch>'9')return false;
   Value=Value*10+(Ch-'0');
  }
  if(Value>255)return false;
  IP=(IP<<8)|Value;
 }
 return LocalAddress(IP);
}

void Word(TArray<uint8>& Bytes,uint32 Value){
 for(int Shift=24;Shift>=0;Shift-=8)Bytes.Add(uint8(Value>>Shift));
}
}

struct FCampWire::FLink {
 ISocketSubsystem* Net=nullptr;
 TArray<FUniqueSocket> Listeners;
 FUniqueSocket Peer;
 FString Address,Message=TEXT("Offline");
 bool Opening=false,Ready=false;
 double LastSeen=0,LastPulse=0;
 TArray<uint8> In,Out;
 int32 Sent=0;
 TArray<TArray<uint8>> Packets;
 int32 Taken=0,Queued=0;

 bool Drop(const TCHAR* Reason){
  Peer.Reset();
  In.Reset();Out.Reset();Packets.Reset();
  Opening=Ready=false;
  Sent=Taken=Queued=0;
  Message=Reason;
  return false;
 }
 bool Start(int32 Port){
  Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
  if(!Net)return Drop(TEXT("Networking unavailable"));
  if(Port<1024||Port>65535)return Drop(TEXT("Invalid co-op port"));
  return true;
 }
 FUniqueSocket Stream(){
  return Net->CreateUniqueSocket(NAME_Stream,TEXT("Mill Road LAN"),FNetworkProtocolTypes::IPv4);
 }
 bool Attach(FUniqueSocket Socket,bool Client){
  if(!Socket||!Socket->SetNonBlocking(true))return Drop(TEXT("Cannot open co-op socket"));
  Socket->SetNoDelay(true);
  Peer=MoveTemp(Socket);
  Opening=Client;
  LastSeen=LastPulse=FPlatformTime::Seconds();
  Message=Client?TEXT("Connecting..."):TEXT("Checking guest...");
  Word(Out,Hello|(Client?2u:1u));
  return true;
 }
 void Accept(){
  for(auto& Listener:Listeners){
   bool Pending=false;
   if(!Listener->HasPendingConnection(Pending)||!Pending)continue;
   auto Remote=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
   FUniqueSocket Guest(Listener->Accept(*Remote,TEXT("Mill Road guest")),FSocketDeleter(Net));
   uint32 IP=0;
   Remote->GetIp(IP);
   // Drain excess connections so a third client never silently takes a vacated seat.
   if(Guest&&!Peer&&LocalAddress(IP))Attach(MoveTemp(Guest),false);
  }
 }
 bool Flush(){
  if(Sent>=Out.Num())return true;
  int32 N=0;
  if(!Peer->Send(Out.GetData()+Sent,FMath::Min(MaxFrame,Out.Num()-Sent),N))
   return Net->GetLastErrorCode()==SE_EWOULDBLOCK;
  Sent+=N;
  if(Sent==Out.Num()){Out.Reset();Sent=0;}
  else if(Sent>=MaxFrame){Out.RemoveAt(0,Sent,EAllowShrinking::No);Sent=0;}
  return true;
 }
 // The first word identifies the build protocol and role. Subsequent words
 // are big-endian payload lengths, with zero reserved for idle heartbeats.
 bool Parse(double Now){
  int32 At=0;
  while(In.Num()-At>=4){
   const auto* P=In.GetData()+At;
   uint32 N=(uint32(P[0])<<24)|(uint32(P[1])<<16)|(uint32(P[2])<<8)|P[3];
   if(!Ready){
    if(N!=(Hello|(Listeners.IsEmpty()?1u:2u)))return Drop(TEXT("Co-op version mismatch"));
    Ready=true;
    Message=Listeners.IsEmpty()?TEXT("Joined host"):TEXT("Guest connected");
   }else{
    if(N>uint32(MaxFrame))return Drop(TEXT("Invalid network packet"));
    if(int32(N)>In.Num()-At-4)break;
    if(N){
     if(Packets.Num()>=128||Queued+int32(N)>MaxBytes)return Drop(TEXT("Co-op inbox full"));
     Packets.AddDefaulted_GetRef().Append(P+4,int32(N));
     Queued+=int32(N);
     At+=int32(N);
    }
   }
   LastSeen=Now;
   At+=4;
  }
  if(At)In.RemoveAt(0,At,EAllowShrinking::No);
  return true;
 }
 void Pump(){
  if(!Listeners.IsEmpty())Accept();
  if(!Peer)return;
  double Now=FPlatformTime::Seconds();
  if(Now-LastSeen>(Ready?QuietLimit:ConnectLimit)){
   Drop(Ready?TEXT("Connection timed out"):TEXT("No reply. Check LAN and address."));return;
  }
  if(Opening){
   // Windows can report a nonblocking connect as successful before the
   // TCP handshake finishes. Never send the greeting before writability.
   if(!Peer->Wait(ESocketWaitConditions::WaitForWrite,FTimespan::Zero()))return;
   Opening=false;
  }
  if(Ready&&Now-LastPulse>1.&&Out.IsEmpty()){Word(Out,0);LastPulse=Now;}
  if(!Flush()){Drop(TEXT("Connection lost"));return;}
  uint8 Chunk[16384];
  for(int Step=0;Step<4;++Step){
   int32 N=0;
   // UE stream sockets return true/0 for would-block and false on FIN.
   if(!Peer->Recv(Chunk,sizeof Chunk,N)){Drop(Listeners.IsEmpty()?TEXT("Host disconnected"):TEXT("Guest left. Waiting..."));return;}
   if(!N)break;
   In.Append(Chunk,N);
   if(!Parse(Now)||N<int32(sizeof Chunk))break;
  }
 }
};

FCampWire::FCampWire():Link(MakeUnique<FLink>()){}
FCampWire::~FCampWire()=default;

void FCampWire::DropPeer(const TCHAR* Reason){Link->Drop(Reason);}

void FCampWire::Close(){
 Link->Listeners.Reset();Link->Address.Reset();Link->Drop(TEXT("Offline"));
}

bool FCampWire::Host(int32 Port){
 Close();
 if(!Link->Start(Port))return false;
 TArray<TSharedPtr<FInternetAddr>> Adapters;
 if(!FParse::Param(FCommandLine::Get(),TEXT("RoadProof")))Link->Net->GetLocalAdapterAddresses(Adapters);
 TArray<uint32> Addresses{Loopback};
 for(const auto& Adapter:Adapters){
  if(!Adapter||Adapter->GetProtocolType()!=FNetworkProtocolTypes::IPv4)continue;
  uint32 IP=0;
  Adapter->GetIp(IP);
  if(LocalAddress(IP)&&Addresses.Num()<9)Addresses.AddUnique(IP);
 }
 // Bind specific local addresses instead of all interfaces on a multi-homed PC.
 for(uint32 IP:Addresses){
  auto Endpoint=Link->Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
  Endpoint->SetIp(IP);Endpoint->SetPort(Port);
  auto Listener=Link->Stream();
  if(!Listener||!Listener->SetNonBlocking(true)||!Listener->Bind(*Endpoint)||!Listener->Listen(2))continue;
  if(Link->Listeners.Num()==0||Link->Address==TEXT("127.0.0.1")||
    ((IP>>16)==0xc0a8&&!Link->Address.StartsWith(TEXT("192.168."))))Link->Address=Endpoint->ToString(false);
  Link->Listeners.Add(MoveTemp(Listener));
 }
 if(!Hosting())return Link->Drop(TEXT("Port unavailable. Close other hosts."));
 Link->Message=Link->Address==TEXT("127.0.0.1")?TEXT("Local PC only. Check LAN."):TEXT("Waiting for guest");
 return true;
}

bool FCampWire::Join(const FString& Address,int32 Port){
 Close();
 uint32 IP=0;
 if(!ReadIP(Address,IP))return Link->Drop(TEXT("Enter a private LAN IPv4 address"));
 if(!Link->Start(Port)||!Link->Attach(Link->Stream(),true))return false;
 auto Endpoint=Link->Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
 Endpoint->SetIp(IP);Endpoint->SetPort(Port);
 if(!Link->Peer->Connect(*Endpoint))return Link->Drop(TEXT("Cannot connect to host"));
 return true;
}

void FCampWire::Tick(float){Link->Pump();}
bool FCampWire::Connected() const{return Link->Ready;}
bool FCampWire::Hosting() const{return !Link->Listeners.IsEmpty();}
bool FCampWire::Busy() const{return Hosting()||Link->Peer.IsValid();}
FString FCampWire::Status() const{return Link->Message;}
FString FCampWire::LocalIP() const{return Link->Address;}

bool FCampWire::Send(const TArray<uint8>& Payload){
 if(!Connected()||Payload.IsEmpty()||Payload.Num()>MaxFrame)return false;
 if(Link->Out.Num()+4+Payload.Num()>MaxBytes)return Link->Drop(TEXT("Slow connection. Rejoin."));
 Word(Link->Out,uint32(Payload.Num()));Link->Out.Append(Payload);
 return true;
}
bool FCampWire::Receive(TArray<uint8>& Payload){
 if(!Link->Packets.IsValidIndex(Link->Taken))return false;
 Payload=MoveTemp(Link->Packets[Link->Taken++]);Link->Queued-=Payload.Num();
 if(Link->Taken==Link->Packets.Num()){Link->Packets.Reset();Link->Taken=0;}
 return true;
}
