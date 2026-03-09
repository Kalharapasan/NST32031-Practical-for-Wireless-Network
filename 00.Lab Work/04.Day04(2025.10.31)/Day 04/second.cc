/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/csma-module.h"
#include "ns3/internet-module.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/netanim-module.h" 

// ** Create the Network Nodes
// Default Network Topology
//
//       10.15.1.0
// n0 -------------- n1   n2   n3   n4
//    point-to-point  |    |    |    |
//                    ================
//                      LAN 10.15.2.0
//In here we can see point-to-point connection part base address is 10.15.1.0 , 
//And LAN network base address 10.15.2.0

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("SecondScriptExample");

int
main(int argc, char* argv[])
{
    bool verbose = true;
    uint32_t nCsma = 3;
    
//Above: verbose = true, and number of CSMA nodes = 3
    
    CommandLine cmd(__FILE__);

    cmd.AddValue("nCsma", "Number of \"extra\" CSMA nodes/devices", nCsma);
    cmd.AddValue("verbose", "Tell echo applications to log if true", verbose);

    cmd.Parse(argc, argv);

    if (verbose)
    {
        LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
        LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);
    }

    nCsma = nCsma == 0 ? 1 : nCsma;
    
// ** Create the nodes **

    NodeContainer p2pNodes;
    p2pNodes.Create(2);
    
// In here, the 1st node was assigned as a p2p node & total CSMA nodes = 3

    NodeContainer csmaNodes; 
    csmaNodes.Add(p2pNodes.Get(1));
    csmaNodes.Create(nCsma);
    
// ** Configure Point-to-Point link **
// The Data Rate is 10 Mbps and Delay is 2 milliseconds.

    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
    pointToPoint.SetChannelAttribute("Delay", StringValue("2ms"));

    NetDeviceContainer p2pDevices;
    p2pDevices = pointToPoint.Install(p2pNodes);

    // ** Configure CSMA link **
    
    CsmaHelper csma;
    csma.SetChannelAttribute("DataRate", StringValue("100Mbps"));
    csma.SetChannelAttribute("Delay", TimeValue(NanoSeconds(6560)));

    NetDeviceContainer csmaDevices;
    csmaDevices = csma.Install(csmaNodes);

// ** Install the Internet Stack on each node **
//Then, I installed p2p node and csma node into the stack 

    InternetStackHelper stack;
    stack.Install(p2pNodes.Get(0));
    stack.Install(csmaNodes);
    
/* 
     * After that, we need to configure the IPv4AddressHelper for
     * Point-to-Point and CSMA interfaces/devices.
     * The configuration uses IP address ranges for each network.
*/
     
    Ipv4AddressHelper address;
    
// Point-to-Point network

    address.SetBase("10.15.1.0", "255.255.255.0");
    Ipv4InterfaceContainer p2pInterfaces;
    p2pInterfaces = address.Assign(p2pDevices);

// CSMA (LAN) network

    address.SetBase("10.15.2.0", "255.255.255.0");
    Ipv4InterfaceContainer csmaInterfaces;
    csmaInterfaces = address.Assign(csmaDevices);
    
// Above, p2p interface base is 10.1.7.0
// and CSMA interface base is 10.2.7.0.

//* Adding UdpEchoClient & UdpEchoServer Application to server and client nodes *
// Configure N0 and N4 as clients, and file server as the server.
// Also, we set the echo server port as 8080 and packet size as 2048 bytes.

    UdpEchoServerHelper echoServer(8080);

    ApplicationContainer serverApps = echoServer.Install(csmaNodes.Get(nCsma));
    serverApps.Start(Seconds(1.0));
    serverApps.Stop(Seconds(10.0));
    
// ** Client Configuration **
// Maximum packet size = 2048 bytes
// Interval time = 1 second
// Maximum packets = 2
    
    UdpEchoClientHelper echoClient(csmaInterfaces.GetAddress(nCsma), 8080);
    echoClient.SetAttribute("MaxPackets", UintegerValue(2));
    echoClient.SetAttribute("Interval", TimeValue(Seconds(1.0)));
    echoClient.SetAttribute("PacketSize", UintegerValue(2048));

    ApplicationContainer clientApps = echoClient.Install(p2pNodes.Get(0));
    clientApps.Start(Seconds(2.0));
    clientApps.Stop(Seconds(10.0));

// ** Populate routing tables **

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

// ** Enable PCAP tracing for Wireshark analysis **

    pointToPoint.EnablePcapAll("second");
    csma.EnablePcap("second", csmaDevices.Get(1), true);
    csma.EnablePcap ("csma3", csmaDevices.Get (3), true); 
    
// ** Network Animation here ***

    AnimationInterface anim("sec.xml"); 
    anim.SetConstantPosition(p2pNodes.Get(0),10.0,10.0); 
    anim.SetConstantPosition(p2pNodes.Get(1),20.0,20.0); 
    anim.SetConstantPosition(csmaNodes.Get(1),30.0,30.0); 
    anim.SetConstantPosition(csmaNodes.Get(2),40.0,40.0); 
    anim.SetConstantPosition(csmaNodes.Get(3),50.0,50.0); 
    
// ** Ascii Trace Metrics ***

    AsciiTraceHelper ascii; 
    pointToPoint.EnableAsciiAll(ascii.CreateFileStream("point2pointsec.tr")); 
    csma.EnableAsciiAll(ascii.CreateFileStream("csmasec.tr")); 

// ** Run the simulation **

    Simulator::Run();
    Simulator::Destroy();
    return 0;
}