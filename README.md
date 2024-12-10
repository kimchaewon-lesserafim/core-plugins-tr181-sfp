# TR-181 SFP Transceiver Manager

SFP is a compact hot-pluggable network interface module used in communications networks. SFP Manager supports the following functionalities:

* TR-181 proposed Data Model implementation
* Separation of “Cage/SFP discovery”
* Abstraction of “LL API” for interfacing with GPIO where it is needed
* Optical Interface instantiation when “P2P Fiber” SFP is installed
* Device.SFPs.Cage.SFP reference to XPON, Optical & ethernet
