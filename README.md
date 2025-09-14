# LIN bus TX scanner [slave node edition] (STM32G431KB)
The [RX](https://github.com/ufnalski/lin_bus_rx_scanner_g431kb) and [TX](https://github.com/ufnalski/lin_bus_tx_scanner_g431kb) scanners are to reverse engineer communication with a slave device. However, to play with a master node we need a LIN bus node that can emulate a slave device that tries to respond by appending payloads to frames initiated by the master node. On the slave side we do not have to find the relevant frame IDs - they are polled by the master node[^1]. The task on our side is to identify the length of the payload and the influence of the particular bytes on the master node, and of course the checksum version (standard vs. enhanced one). Everything mentioned is done using brute force. The code was tested using a [climatronic panel for Opel Crossland X](https://github.com/ufnalski/opel_crossland_climatronic_panel_g431kb) (2018).

[^1]: [LIN Bus Explained - A Simple Intro [2025]](https://www.csselectronics.com/pages/lin-bus-protocol-intro-basics) (CSS Electronics)

![Opel Crossland X climatronic panel in action](/Assets/Images/opel_crossland_climatronic_in_action.jpg)
![Opel Crossland X climatronic panel LIN frames](/Assets/Images/lin_bus_slave_scanner_trace.JPG)

> [!NOTE]
> The implementation uses standard functions from STM32G4xx_HAL_Driver which are sufficient to communicate with automotive LIN master devices, i.e. to successfully respond to them. However, be warned that my current implementation is not compliant with the standard - no break detection and no syncing action take place. For those who want to improve on that, the UART LIN break detection interrupt is managed [here](https://community.st.com/t5/stm32-mcus-products/stm32f09xx-usart-lin-break-interrupt-management-using-hal/td-p/306369).

> [!IMPORTANT]
> Be aware that the communication protocol proposed [in this video](https://www.youtube.com/watch?v=u1MbUQcbw0g) is not compliant with the standard and it will not work in the case of automotive parts - a slave should not send the break, sync and ID fields. The slave node only appends the frame initiated by the master node with the payload and the checksum byte. The slave node is always polled for the data. The slave node cannot initiate communication. It only replies to a request from the master node. This prevents collisions.

# Missing files?
Don't worry :slightly_smiling_face: Just log in to MyST and hit Alt-K to generate /Drivers/CMCIS/ and /Drivers/STM32G4xx_HAL_Driver/ based on the .ioc file. After a couple of seconds your project will be ready for building.

# Call to action
Create your own [home laboratory/workshop/garage](http://ufnalski.edu.pl/control_engineering_for_hobbyists/2025_dzien_otwarty_we/Dzien_Otwarty_WE_2025_Control_Engineering_for_Hobbyists.pdf)! Get inspired by [ControllersTech](https://www.youtube.com/@ControllersTech), [DroneBot Workshop](https://www.youtube.com/@Dronebotworkshop), [Andreas Spiess](https://www.youtube.com/@AndreasSpiess), [GreatScott!](https://www.youtube.com/@greatscottlab), [bitluni's lab](https://www.youtube.com/@bitluni), [ElectroBOOM](https://www.youtube.com/@ElectroBOOM), [Phil's Lab](https://www.youtube.com/@PhilsLab), [atomic14](https://www.youtube.com/@atomic14), [That Project](https://www.youtube.com/@ThatProject), [Paul McWhorter](https://www.youtube.com/@paulmcwhorter), [Max Imagination](https://www.youtube.com/@MaxImagination), [Nikodem Bartnik](https://www.youtube.com/@nikodembartnik), [Stuff Made Here](https://www.youtube.com/@StuffMadeHere), [Mario's Ideas](https://www.youtube.com/@marios_ideas), [Aaed Musa](https://www.aaedmusa.com/), and many other professional hobbyists sharing their awesome projects and tutorials! Shout-out/kudos to all of them!

> [!WARNING]
> Automotive reverse engineering - do try this at home :exclamation:

200+ challenges to start from: [Control Engineering for Hobbyists at the Warsaw University of Technology](http://ufnalski.edu.pl/control_engineering_for_hobbyists/Control_Engineering_for_Hobbyists_list_of_challenges.pdf).

Stay tuned :sunglasses:
