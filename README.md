# 框架使用说明

Ciallo～(∠・ω\< )⌒★  
欢迎光临\~  
感谢您选择本框架喵  
本项目为基于DM‐MC02 开发板（STM32H723VGT6）的开发框架喵  
本项目使用了STM32cubeMX喵，如果你有的话会更方便喵  
本项目是Cmake工程，用arm-none-eabi-gcc进行编译与链接，构建工具是ninja。推荐直接安装 STM32CubeCLT。  
（下图是Clion的设置界面）

<img src="README_assets/image01.png" width="554" alt="CLion 工具链设置界面" style="max-width: 100%; height: auto;" />

推荐使用Clion，用openOCD，ST-link。（需要相关cfg文件）  
本项目默认使用freertos喵

# 框架实现内容及其用法

目录：  
[板载WS2812](#sec-led)  
[板载蜂鸣器](#sec-buzzer)  
[串口](#sec-uart)  
[CAN](#sec-can)  
[板载BMI088](#sec-bmi088)  
[电机控制组件](#sec-motor)  
[DT7 & DR16 2.4 GHz 遥控接收组件](#sec-remote)  
[pid组件](#sec-pid)  
[姿态解算组件](#sec-attitude)  
[cherryUSB模拟串口](#sec-usb)  
[FlashDB](#sec-flashdb)

<a id="sec-led"></a>本框架实现了板载WS2812的封装，位于bsp/led，  
占用了SPI6通道，  
提供API“void LED(uint8\_t R,uint8\_t G,uint8\_t B)”，  
参数取值0\~255，含义为亮度，  
提供API“void LED\_Init(void)”  
效果为LED(200,200,200)。

<a id="sec-buzzer"></a>本框架实现了板载蜂鸣器的封装，位于bsp/buzzer，  
占用了TIM12的通道2，  
提供API“int buzzer(int Hz, uint8\_t volume)”  
参数一为频率，取值16\~500000，  
参数二为响度，取值为0\~100，0无声，100最响，  
成功返回1，失败返回-1.

<a id="sec-uart"></a>本框架实现了对HAL库串口的再封装，位于bsp/uart，  
如何使用串口？  
首先需要在STM32CubeMX中打开相应串口，开启中断与DMA，  
然后调用void UART\_Init(UART\_ID id, UART\_HandleTypeDef \*huart，  
p\_data\_process data\_process\_x)进行注册：  
参数一是枚举变量，如图所示，相当于在给所用串口起名字

<img src="README_assets/image02.png" width="171" alt="UART_ID 串口枚举定义" style="max-width: 100%; height: auto;" />

参数二是所用串口句柄，  
参数三是接受处理函数的指针，需要使用者自行定义一个格式为  
typedef void(\*p\_data\_process)(uint8\_t\* , uint16\_t);的函数填入，  
对接收到的数据的处理放在此函数中。不需要的话就写NULL。  
下面是真正的使用：  
发送：提供API“int UART\_DMA\_Transmit(UART\_ID id, uint8\_t \*data, uint32\_t size)”和“int UART\_printf\_Transmit(UART\_ID id, const char\* format, ...)”一个正常发送，一个以字符串形式发送，使用方式想必看函数定义便能猜到，若难以理解，请联系QQ3054744780以获得技术支持😘❤️，封装效果后面会说明。  
接收：接收逻辑为自动接收，收完触发初始化时注册的处理函数。

封装逻辑与效果：  
为收发增加了缓冲区；增加了错误记录机制；采用了error回调函数在错误时清除标志位以继续运行。  
主要代码逻辑：  
发送逻辑：  
UART\_DMA\_Transmit会先把要发的数据放进一个环形缓冲区，大小定义在.h：\#define TX\_BUF\_SIZE 256，可修改，然后检查DMA是否在忙，若忙，就直接返回，记下对应状态记录，若不忙，就将环形缓冲区里的数据再次转移到第二缓冲区，一次最多转走\#define TX\_Middle\_BUF  
\_SIZE 64个，然后HAL\_UART\_Transmit\_DMA。  
当DMA发送完成触发发送回调，若检测到环形缓冲区里还有数据就转移到第二缓冲区，一次最多转走\#define TX\_Middle\_BUF\_SIZE 64个，然后HAL\_UART\_Transmit\_DMA。  
接收逻辑：  
接收部分采用双缓冲区结构，接收回调中直接调用初始化时注册的数据处理函数，对于处理复杂的数据，建议不要直接在数据处理函数里处理，而是只将数据读出来就结束以免阻塞中断，接受回调里先调用HAL\_UARTEx\_ReceiveToIdle\_DMA把数据读到B区，然后调用数据处理函数处理A区的数据，然后下次回调时换成处理B区的，循环往复。

全部具体代码逻辑解释起来较为麻烦，若实在看不懂请联系QQ3054744780以获得技术支持😘❤️.

状态指示：  
本串口封装设计了如下状态指示：  
定义了两个串口状态标志uart\_error和Device\_List\[id\].status  
uart\_error：  
初始为0，  
正常运行成功变0，  
当普通发送  size == 0 \|\| id \< 1 \|\| id \> 10 \|\| data == NULL \|\|   
Device\_List\[id\].huart == NULL即“初始化或错误的使用”时变-101，  
发送回调  找不到id时-102，  
printf发送  id \< 1 \|\| id \> Device\_num \|\| Device\_List\[id\].huart == NULL \|\| format == NULL时-103，  
printf发送  vsnprintf返回值\<=0时-104，  
接收回调找不到id时-105，  
错误回调找不到id时-106，

Device\_List\[id\].status ：  ↩
初始化会赋值1，  ↩
正常运行会赋值1/2，
发送环形缓冲区放不下本次数据会赋值-1，  ↩
发送函数HAL发送函数返回HAL\_ERROR会赋值-2，  ↩
发送函数HAL发送函数返回HAL\_BUSY会赋值-3，  ↩
发送函数HAL发送函数返回HAL\_TIMEOUT会赋值-4，  ↩
上次数据未发送完成导致本次数据在环形缓冲区等待发送会赋值-5（注：此为正常现象，非错误），  ↩
发送回调函数HAL发送函数返回HAL\_ERROR会赋值-6，  ↩
发送回调函数HAL发送函数返回HAL\_BUSY会赋值-7，  ↩
发送回调函数HAL发送函数返回HAL\_TIMEOUT会赋值-8，  ↩
printf发送缓冲区塞不下本次消息-9.  ↩
及5个硬件错误：

<img src="README_assets/image03.png" width="191" alt="串口硬件错误对应状态码" style="max-width: 100%; height: auto;" />

接收回调

<img src="README_assets/image04.png" width="553" alt="串口发送回调错误记录代码" style="max-width: 100%; height: auto;" />

并定义了环形日志套餐：  
int16\_t uart\_record\[1024\] = \{0\};错误记录日志，记录下对应错误码  
uint32\_t uart\_record\_tick\[1024\] = \{0\};错误发生时间，  
uint8\_t uart\_record\_id\[1024\] = \{0\};错误设备的id，  
uint8\_t uart\_error\_count\[Device\_num + 1\] = \{0\};某id的错误次数，  
（上面的记录不包括-5事件）  
当发生错误时自动记录，  
都在.h中extern了。

同时提供了函数void UART\_get\_status(UART\_ID id, int8\_t\* get\_buf)  
获取最后一次状态码，用于VOFA实时打印。  
但未能实现每个错误自动实时VOFA打印，若串口打印频率低会漏打印，若要全部信息，需要user自己在上层实现或在调试模式下打断点直接查看这些数组。

<a id="sec-can"></a>本框架实现了CAN的HAL库的再封装  
can的MX配置默认为

<img src="README_assets/image05.png" width="415" alt="CAN 的 STM32CubeMX 配置界面" style="max-width: 100%; height: auto;" />

且要求MX中CAN123常开，无论是否使用  
有需自行更改

使用CAN，首先要调用int CAN\_init(FDCAN\_HandleTypeDef \*hfdcan);进行CAN注册，注册后要使用某路CAN就用对应枚举变量FDCAN\_1/2/3。

<img src="README_assets/image06.png" width="272" alt="CAN_name 枚举定义" style="max-width: 100%; height: auto;" />

发送直接使用int CAN\_send(CAN\_name name, uint32\_t message\_id, uint8\_t \*data, uint8\_t length);即可，  
接收与id绑定，需要先用int CAN\_id\_register(CAN\_name name, uint32\_t id, p\_can\_process callback);注册接收id，回调函数指针类型p\_can\_process格式为(CAN\_name name, uint32\_t id, const uint8\_t \*data, uint8\_t length)，然后自动接收，调用注册的回调函数。

更多信息请联系QQ3054744780以获得技术支持😘❤️

状态指示：  
1.error统计函数找不到name将can\_error\_record\_error置为1  
2.
像串口一样，我设计了

<img src="README_assets/image07.png" width="432" alt="CAN 错误记录数组定义" style="max-width: 100%; height: auto;" />

特别的：name为0意为错误的name，id为-1意为此错误与id无关，-2意味此错误与id有关但id无从得知。  
和

<img src="README_assets/image08.png" width="172" alt="CAN 状态成员定义" style="max-width: 100%; height: auto;" />

用void CAN\_get\_status(CAN\_name name, int16_t can\_buf)获取当前status，错误日志可直接访问。

错误码：  ↩
本次注册id超过24，-111，  ↩
初始化时设置失败-102\~-105，具体看代码，  ↩
接收回调找不到name-106，  ↩
错误回调找不到name-107，  ↩
发送时name错误-108，  ↩
初始化时name错误-109，  ↩
过滤器注册name错误-110，  ↩
过滤器注册超最大数量被拒-111，  ↩
过滤器注册时id超最大值-112，  ↩
发送id超最大值-113，  ↩
过滤器注册失败-114，  ↩
发送data指针为NULL-115，

错误的发送长度-1，  
发送失败-2\~-4，

<img src="README_assets/image09.png" width="553" alt="CAN 发送回调错误记录代码" style="max-width: 100%; height: auto;" />

读FIFO失败-5\~-7，

<img src="README_assets/image10.png" width="554" alt="CAN 错误回调错误记录代码" style="max-width: 100%; height: auto;" />

接收回调找不到id-8，  
FIFO满事件-9，  
can进入BUS\_OFF错误状态-10。

<a id="sec-bmi088"></a>本框架实现了板载imu：BMI088的封装  
用int BMI088\_init(void)初始化，配置选择如下

<img src="README_assets/image11.png" width="553" alt="BMI088 配置参数" style="max-width: 100%; height: auto;" />

用int BMI088\_Transmit(BMI088\_Device device, uint8\_t address, uint8\_t choice)写寄存器，  
用int BMI088\_Read(uint8\_t device, uint8\_t address)读寄存器，  
用int BMI088\_update(BMI088\_Data\_t \*output)获取当前数据，  
单位为g和度每秒，结构体成员如图，

<img src="README_assets/image12.png" width="282" alt="BMI088_Data_t 结构体定义" style="max-width: 100%; height: auto;" />

<a id="sec-motor"></a>本框架实现了motor组件的实现，位于component/motor  
使用一个电机，首先需要在component/motor里更新部分封装信息和给出本电机的相关信息。  
首先要改在motor.h里的这两个宏，

<img src="README_assets/image13.png" width="242" alt="MOTOR_NUM 与 GROUP_NUM 宏定义" style="max-width: 100%; height: auto;" />

MOTOR\_NUM 是已收录电机数量  
GROUP\_NUM是已收录电机组数量（简单来说，电机组就是由一个控制帧共同控制的电机组成的，比如GM6020的1234号电机可以构成一个电机组）  
这里MOTOR\_NUM为7是本框架已经收录了GM6020的1\~7的电机对象信息  
GROUP\_NUM为4是已经录入的GM6020的GM6020\_1234\_I , GM6020\_567\_I , GM6020\_1234\_V , GM6020\_567\_V ,四个电机组。

改完宏后，我们要把电机和电机组的名字写进枚举变量

<img src="README_assets/image14.png" width="116" alt="电机与电机组枚举定义" style="max-width: 100%; height: auto;" />

这里我已经将GM6020相关的写入，

接下来看这些宏是否需要更改：

<img src="README_assets/image15.png" width="489" alt="电机组件配置宏定义" style="max-width: 100%; height: auto;" />

第一个应该为当前所有收录的电机组的电机成员最大数，目前是GM6020\_1234\_I/V的4个，  
第二个是所用的电机的最大的控制字节长度，GM6020都是两个字节，这里写2，  
第三个是发送缓冲区的大小，看你需要多大了，由于是用CAN发送的，所以最大支持64，目前GM6020都是8字节的帧，  
第四个是判断超时的时限，单位ms，

接下来去motor.c录入电机信息  
找到函数void Motor\_information\_pre\_and\_init(void)  
照着我已经写好的GM6020一项项赋值，首先是

<img src="README_assets/image16.png" width="420" alt="电机组发送 ID 配置" style="max-width: 100%; height: auto;" />

然后是

<img src="README_assets/image17.png" width="426" alt="电机组数据长度配置" style="max-width: 100%; height: auto;" />

等，总之我写的有注释，一项项填好就可以了，  
注：遇到疑问请联系QQ3054744780以获得技术支持😘❤️，  
其中最后一项是接受回调函数，需要用户自己在这里写好处理函数，本框架已经写了一个适用于GM6020的callback1并已录入

<img src="README_assets/image18.png" width="401" alt="电机接收回调注册代码" style="max-width: 100%; height: auto;" />

到这里录入工作就完成了！恭喜恭喜！  
下面是使用：  
首先调用一次Motor\_information\_pre\_and\_init进行初始化，本框架已在main.c中帮您调用，  
然后要使用void Motor\_register(Motor\_name motor\_name, CAN\_name can\_name, Motor\_group\_name group\_name)进行电机注册，Motor\_  
name和Motor\_group\_name在前面的图里出现过，在此不做解释了。  
然后就可以真正的使用了  
用void Motor\_writein(Motor\_name motor\_name, int16\_t output)向目标电机所在帧写入值，  
用int Motor\_send(Motor\_group\_name group\_name)发送目标组的所有的帧  
用void Motor\_get\_motor\_status(Motor\_name motor\_name, Motor\_  
struct\* motor)获取当时的反馈数据

再次温馨提示：遇到任何问题请联系QQ3054744780以获得技术支持😘❤️（不保证解决）  
同串口和CAN，motor也有错误记录套装

<img src="README_assets/image19.png" width="411" alt="电机错误记录数组定义" style="max-width: 100%; height: auto;" />

和

<img src="README_assets/image20.png" width="454" alt="电机状态字段定义" style="max-width: 100%; height: auto;" />

目前的异常图鉴有：  
-1：该电机被判定离线；  
-2：CAN\_send状态异常，即CAN的问题，去找CAN的record去；  
-3：callback\_1接收到的GM6020的数据非8字节（出问题了）；  
-4：Motor\_writein超限写入（超出规定取值范围）；  
还有一些次重要的安全检查我懒得写了，错误记录有专门的函数void Motor\_record\_error(Motor\_name motor\_name, int16\_t error)用起来非常方便，还想做什么记录或什么检查user你自己写吧我累了😔💀

遇到......任何问题......请联系......QQ3054744780......以获得...技术...支持.........😘...😔...❤️...😔（不保证...解决.........）

<a id="sec-remote"></a>本框架实现了DT7 & DR16 2.4 GHz 遥控接收系统的remote组件，占用了串口5作为接收通道，  
使用int Get\_Remote\_data(remote\_data\_type \*get\_struct)获取当前信息，我将ch通道的值减去了中间值1024，现取值范围为+-660。

<img src="README_assets/image21.png" width="464" alt="remote_data_type 结构体定义" style="max-width: 100%; height: auto;" />

依旧错误记录套装

<img src="README_assets/image22.png" width="553" alt="remote_record_error 错误记录函数" style="max-width: 100%; height: auto;" />

和  
结构体里的status，  
-1：回调data == NULL \|\| length == 0（接收出现问题）  
-2：本次解析未找到有效帧  
-3，使用Get\_Remote\_data时传入空指针  
-4，判定离线  
其他想要什么自己加。

<a id="sec-pid"></a>本框架写了pid组件，位于component/pid，  ↩
使用PID首先用int PID\_Init(PID\_member \*pid, float p, float i, float d, double integral\_limit, double output\_limit)进行注册，PID\_member\*给一个空结构体变量的指针即可。  ↩
然后向double PID(PID\_member \*pid, double goal, double real, float dt);  ↩
输入目标值，真实值，dt，该函数返回PID计算结果。  ↩
提供int PID\_Reset(PID\_member \*pid);重置该PID。

<a id="sec-attitude"></a>本框架写了姿态解算组件，位于component/attitude  
本组件采用Mahony算法，由AI完成，  
使用：  
首先需要一个

<img src="README_assets/image23.png" width="232" alt="Attitude 结构体定义" style="max-width: 100%; height: auto;" />

类型的结构体变量，  
然后调用void Attitude\_Init(Attitude \*attitude)初始化（注：函数里用了osdelay，请在freertos里 初始化）  
void Attitude\_Update(Attitude \*attitude, const float gyro\_dps\[3\], const float accel\_g\[3\], float dt)是数据解算，参数2，3与BMI088封装里结构体的成员单位一致。

<img src="README_assets/image24.png" width="239" alt="BMI088_Data_t 结构体定义" style="max-width: 100%; height: auto;" />

此外提供了void Attitude\_Reset(Attitude \*attitude)重置该结构体

<a id="sec-usb"></a>在AI的大量辅助下，本框架移植了cherryUSB1.6.1，使用层位于bsp/usb\_cherryUSB  
目前仅注册了一个CDC 模拟串口，（状态通知端点虽已注册但未投入使用）  
发送：相关初始化已经在main.c里调用，要发送直接使用int usb\_cdc\_send(const uint8\_t \*data, uint32\_t len)  
接收：若要接收，请自行创建一个上层处理函数，类型为

<img src="README_assets/image25.png" width="553" alt="USB 接收回调类型定义" style="max-width: 100%; height: auto;" />

然后用void usb\_cdc\_register\_rx\_callback(usb\_cdc\_rx\_callback\_t call  
back)将函数注册进去（逻辑同串口）

<a id="sec-flashdb"></a>在AI的大量辅助下，本框架移植了FlashDB 2.2.0，  
底层驱动位于bsp/W25Q64\_Flash，占用了OSPI1；  
连接层位于FlashDB/user/fal\_flash\_w25q64\_port.c,  
相关使用在FlashDB/user中完成，  
目前只启用了KVDB（键值数据库）未启用TSDB（时序数据库），  
目前只声明了一个分区"fdb\_kvdb1"，大小1MB，地址从0开始，  
分区和数据库一一对应，用fdb\_err\_t fdb\_kvdb\_init(fdb\_kvdb\_t db, const char \*name, const char \*path, struct fdb\_default\_kv \*default\_kv, void \*user\_data)进行初始化和绑定，本框架已在main.c中创建了数据库对象

<img src="README_assets/image26.png" width="283" alt="fdb_kvdb_t 数据库对象定义" style="max-width: 100%; height: auto;" />

并调用了init将其与分区"fdb\_kvdb1"绑定：

<img src="README_assets/image27.png" width="553" alt="fdb_kvdb_init 初始化调用" style="max-width: 100%; height: auto;" />

这里面第二个参数是给数据库起的名字，用于日志中显示。

读与写：  
需要分为字符串和其他来说，首先讲字符串：  
存储时我们要给要存储的数据起名字，称为“键”，  
用fdb\_err\_t fdb\_kv\_set(fdb\_kvdb\_t db, const char \*key, const char \*value)写入，参数一是数据库句柄，二是键名，三是存入的字符串，例：

<img src="README_assets/image28.png" width="361" alt="fdb_kv_set 写入示例" style="max-width: 100%; height: auto;" />

（注：可以对已经存在的键用set，就是更新键值）

用char \*fdb\_kv\_get(fdb\_kvdb\_t db, const char \*key)读取，参数是数据库句柄和键名，例：

<img src="README_assets/image29.png" width="306" alt="fdb_kv_get 读取示例" style="max-width: 100%; height: auto;" />

注意，fdb\_kv\_get() 返回的是 FlashDB 内部的静态缓冲区，下一次调用 fdb\_kv\_get() 可能会把它覆盖掉。如果后面还要使用这个值，最好马上复制到自己的变量里。

用fdb\_err\_t fdb\_kv\_del(fdb\_kvdb\_t db, const char \*key)删除键，

上面是保存字符串，  
然后是保存数字、数组、结构体：  
需要先创建一个struct fdb\_blob blob;  
然后用fdb\_blob\_t fdb\_blob\_make(fdb\_blob\_t blob, const void \*value  
\_buf, size\_t buf\_len)设置好此blob，  
再用fdb\_err\_t fdb\_kv\_set\_blob(fdb\_kvdb\_t db, const char \*key, fdb\_  
blob\_t blob)写入，  
不难注意到函数fdb\_blob\_make的返回值就是blob结构体类型本身，所以通常直接写进 fdb\_kv\_set\_blob当参数，例：

<img src="README_assets/image30.png" width="386" alt="fdb_blob 写入示例" style="max-width: 100%; height: auto;" />

用size\_t fdb\_kv\_get\_blob(fdb\_kvdb\_t db, const char \*key, fdb\_blob\_t blob)读取，例：

<img src="README_assets/image31.png" width="433" alt="fdb_kv_get_blob 读取示例" style="max-width: 100%; height: auto;" />
