#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/csma-module.h"
#include "ns3/internet-module.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("SecondScriptExample");

int main(int argc, char* argv[])
{
    // Enable logging for echo applications
    bool verbose = true;
    CommandLine cmd(__FILE__);
    cmd.AddValue("verbose", "Tell echo applications to log if true", verbose);
    cmd.Parse(argc, argv);

    if (verbose)
    {
        LogComponentEnable("UdpEchoClientApplication", LOG_LEVEL_INFO);
        LogComponentEnable("UdpEchoServerApplication", LOG_LEVEL_INFO);
    }

    // Number of CSMA nodes (extra workstations)
    uint32_t nCsma = 3;

    // Create network nodes (File server and workstations)
    NodeContainer p2pNodes; 
    p2pNodes.Create(2);  // Create two nodes for point-to-point link (File Server and Workstation 1)

    NodeContainer csmaNodes; 
    csmaNodes.Add(p2pNodes.Get(1)); // Add the second p2p node (Workstation 1) as a CSMA node
    csmaNodes.Create(nCsma); // Create additional CSMA nodes for Workstation 2, 3, etc.

    // Point-to-Point link between the File Server and Workstation 1
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
    pointToPoint.SetChannelAttribute("Delay", StringValue("2ms"));
    NetDeviceContainer p2pDevices = pointToPoint.Install(p2pNodes);

    // CSMA network between the file server and workstations
    CsmaHelper csma;
    csma.SetChannelAttribute("DataRate", StringValue("10Mbps"));
    csma.SetChannelAttribute("Delay", TimeValue(NanoSeconds(6560)));
    NetDeviceContainer csmaDevices = csma.Install(csmaNodes);

    // Install Internet stack on all nodes
    InternetStackHelper stack;
    stack.Install(p2pNodes.Get(0)); // Install on File Server
    stack.Install(csmaNodes); // Install on all Workstations

    // Assign IP addresses
    Ipv4AddressHelper address;

    // Set up IP addresses for point-to-point link (File Server to Workstation 1)
    address.SetBase("10.15.1.0", "255.255.255.0");
    Ipv4InterfaceContainer p2pInterfaces = address.Assign(p2pDevices);

    // Set up IP addresses for CSMA network (Workstation 1, Workstation 2, etc.)
    address.SetBase("10.15.2.0", "255.255.255.0");
    Ipv4InterfaceContainer csmaInterfaces = address.Assign(csmaDevices);

    // Set up UdpEchoServer (File Server)
    UdpEchoServerHelper echoServer(9);  // File Server will listen on port 9
    ApplicationContainer serverApps = echoServer.Install(csmaNodes.Get(nCsma)); // Install on last workstation
    serverApps.Start(Seconds(1.0));
    serverApps.Stop(Seconds(10.0));

    // Set up UdpEchoClient for Workstation 1
    UdpEchoClientHelper echoClient(csmaInterfaces.GetAddress(nCsma), 9);  // Workstation 1 to File Server
    echoClient.SetAttribute("MaxPackets", UintegerValue(2)); // Maximum packets = 2
    echoClient.SetAttribute("Interval", TimeValue(Seconds(1.0))); // Interval = 1 second
    echoClient.SetAttribute("PacketSize", UintegerValue(1024)); // Maximum packet size = 1024 bytes

    ApplicationContainer clientApps = echoClient.Install(p2pNodes.Get(0)); // Install client on Workstation 1
    clientApps.Start(Seconds(2.0));
    clientApps.Stop(Seconds(10.0));

    // Set up UdpEchoClient for Workstation 2 (similar to Workstation 1)
    echoClient.SetAttribute("MaxPackets", UintegerValue(2)); // Maximum packets = 2
    echoClient.SetAttribute("Interval", TimeValue(Seconds(1.0))); // Interval = 1 second
    echoClient.SetAttribute("PacketSize", UintegerValue(1024)); // Maximum packet size = 1024 bytes

    clientApps = echoClient.Install(csmaNodes.Get(1)); // Install client on Workstation 2
    clientApps.Start(Seconds(2.0));
    clientApps.Stop(Seconds(10.0));

    // Set up routing tables (needed for correct routing in larger topologies)
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // Enable PCAP tracing for debugging and analysis
    pointToPoint.EnablePcapAll("second");
    csma.EnablePcap("second", csmaDevices.Get(1), true);

    // Run the simulation
    Simulator::Run();
    Simulator::Destroy();

    return 0;
}
