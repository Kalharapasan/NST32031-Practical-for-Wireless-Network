/* 
 * Network Topology Simulation
 * Figure 01 Implementation using NS3
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/csma-module.h"
#include "ns3/netanim-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("ICTNetworkTopology");

int main(int argc, char *argv[])
{
    // Enable logging
    LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
    LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);

    // Create nodes
    // Subnet 1: Workstation1, Router1
    NodeContainer subnet1Nodes;
    subnet1Nodes.Create(2); // Node 0: Workstation1, Node 1: Router1

    // Subnet 2: Router1, Router2
    NodeContainer subnet2Nodes;
    subnet2Nodes.Add(subnet1Nodes.Get(1)); // Router1
    subnet2Nodes.Create(1); // Node 2: Router2

    // Subnet 3: Router2, Router3
    NodeContainer subnet3Nodes;
    subnet3Nodes.Add(subnet2Nodes.Get(1)); // Router2
    subnet3Nodes.Create(1); // Node 3: Router3

    // Subnet 4: Router2, Router4
    NodeContainer subnet4Nodes;
    subnet4Nodes.Add(subnet2Nodes.Get(1)); // Router2
    subnet4Nodes.Create(1); // Node 4: Router4

    // Subnet 5: Router3 + CSMA network (File Server, Workstation2, Printer)
    NodeContainer subnet5Nodes;
    subnet5Nodes.Add(subnet3Nodes.Get(1)); // Router3
    subnet5Nodes.Create(3); // Node 5: File Server, Node 6: Workstation2, Node 7: Printer

    // Configure Point-to-Point links
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("3ms"));

    // Install Point-to-Point devices
    NetDeviceContainer subnet1Devices = p2p.Install(subnet1Nodes);
    NetDeviceContainer subnet2Devices = p2p.Install(subnet2Nodes);
    NetDeviceContainer subnet3Devices = p2p.Install(subnet3Nodes);
    NetDeviceContainer subnet4Devices = p2p.Install(subnet4Nodes);

    // Configure CSMA for Subnet 5
    CsmaHelper csma;
    csma.SetChannelAttribute("DataRate", StringValue("275Mbps"));
    csma.SetChannelAttribute("Delay", TimeValue(NanoSeconds(500)));

    NetDeviceContainer subnet5Devices = csma.Install(subnet5Nodes);

    // Install Internet Stack
    InternetStackHelper stack;
    stack.Install(subnet1Nodes.Get(0)); // Workstation1
    stack.Install(subnet1Nodes.Get(1)); // Router1
    stack.Install(subnet2Nodes.Get(1)); // Router2
    stack.Install(subnet3Nodes.Get(1)); // Router3
    stack.Install(subnet4Nodes.Get(1)); // Router4
    stack.Install(subnet5Nodes.Get(1)); // File Server
    stack.Install(subnet5Nodes.Get(2)); // Workstation2
    stack.Install(subnet5Nodes.Get(3)); // Printer

    // Assign IP addresses
    Ipv4AddressHelper address;

    // Subnet 1: 10.1.1.0/24
    address.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer subnet1Interfaces = address.Assign(subnet1Devices);

    // Subnet 2: 10.1.2.0/24
    address.SetBase("10.1.2.0", "255.255.255.0");
    Ipv4InterfaceContainer subnet2Interfaces = address.Assign(subnet2Devices);

    // Subnet 3: 10.1.3.0/24
    address.SetBase("10.1.3.0", "255.255.255.0");
    Ipv4InterfaceContainer subnet3Interfaces = address.Assign(subnet3Devices);

    // Subnet 4: 10.1.4.0/24
    address.SetBase("10.1.4.0", "255.255.255.0");
    Ipv4InterfaceContainer subnet4Interfaces = address.Assign(subnet4Devices);

    // Subnet 5: 10.1.5.0/24
    address.SetBase("10.1.5.0", "255.255.255.0");
    Ipv4InterfaceContainer subnet5Interfaces = address.Assign(subnet5Devices);

    // Enable routing
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // Install Echo Server on File Server (Node 5)
    UdpEchoServerHelper echoServer(9);
    ApplicationContainer serverApps = echoServer.Install(subnet5Nodes.Get(1));
    serverApps.Start(Seconds(1.0));
    serverApps.Stop(Seconds(10.0));

    // Install Echo Client on Workstation1 (Node 0)
    UdpEchoClientHelper echoClient(subnet5Interfaces.GetAddress(1), 9);
    echoClient.SetAttribute("MaxPackets", UintegerValue(1));
    echoClient.SetAttribute("Interval", TimeValue(Seconds(1.0)));
    echoClient.SetAttribute("PacketSize", UintegerValue(2048));

    ApplicationContainer clientApps = echoClient.Install(subnet1Nodes.Get(0));
    clientApps.Start(Seconds(2.0));
    clientApps.Stop(Seconds(10.0));

    // Enable ASCII tracing for Point-to-Point
    AsciiTraceHelper ascii;
    p2p.EnableAsciiAll(ascii.CreateFileStream("Point2Point.tr"));

    // Enable ASCII tracing for CSMA
    csma.EnableAsciiAll(ascii.CreateFileStream("Csma.tr"));

    // Enable PCAP tracing for Subnet 2 Node 2 (Router2)
    p2p.EnablePcap("subnet2", subnet2Devices.Get(1), true);

    // Set up NetAnim
    AnimationInterface anim("ICTAnim.xml");
    
    // Set node positions for animation
    // Subnet 1 nodes
    anim.SetConstantPosition(subnet1Nodes.Get(0), 10.0, 10.0); // Workstation1
    anim.SetConstantPosition(subnet1Nodes.Get(1), 20.0, 20.0); // Router1
    
    // Subnet 2 node (Router2)
    anim.SetConstantPosition(subnet2Nodes.Get(1), 30.0, 30.0); // Router2
    
    // Subnet 3 node (Router3)
    anim.SetConstantPosition(subnet3Nodes.Get(1), 40.0, 40.0); // Router3
    
    // Subnet 4 node (Router4)
    anim.SetConstantPosition(subnet4Nodes.Get(1), 50.0, 50.0); // Router4
    
    // Subnet 5 CSMA nodes
    anim.SetConstantPosition(subnet5Nodes.Get(1), 60.0, 60.0); // File Server
    anim.SetConstantPosition(subnet5Nodes.Get(2), 70.0, 50.0); // Workstation2
    anim.SetConstantPosition(subnet5Nodes.Get(3), 80.0, 60.0); // Printer

    // Run simulation
    Simulator::Stop(Seconds(10.0));
    Simulator::Run();
    Simulator::Destroy();

    return 0;
}