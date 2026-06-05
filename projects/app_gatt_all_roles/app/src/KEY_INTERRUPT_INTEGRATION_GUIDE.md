/**
 ****************************************************************************************
 * KEY INTERRUPT HANDLER INTEGRATION GUIDE
 ****************************************************************************************
 * 
 * 按键中断处理 - 集成指南
 * 
 * 这个模块将轮询的按键检测改为GPIO中断回调的方式，避免按键动作被程序阻塞。
 * 
 * ================================
 * 1. 集成步骤
 * ================================
 * 
 * A. 在 main.c 中包含头文件：
 *    #include "app_key.h"
 * 
 * B. 定义按键事件处理回调函数（在 app.c 或 app_task.c 中）：
 * 
 *    void app_key_event_handler(key_event_t event)
 *    {
 *        switch (event)
 *        {
 *            case KEY_EVENT_SHORT_PRESS:
 *                uart_printf("Short press detected\r\n");
 *                // 处理短按：如切换广告状态、开始扫描等
 *                break;
 *            
 *            case KEY_EVENT_LONG_PRESS:
 *                uart_printf("Long press detected\r\n");
 *                // 处理长按：如配对模式、恢复出厂设置等
 *                break;
 *            
 *            case KEY_EVENT_RELEASE:
 *                uart_printf("Key released\r\n");
 *                // 处理释放事件
 *                break;
 *        }
 *    }
 * 
 * C. 在程序初始化阶段（main() 的 enter_normal_app_mode() 之前）调用：
 * 
 *    app_key_init(app_key_event_handler);
 * 
 * D. 从主循环中移除轮询代码：
 *    
 *    删除：
 *    if(key_press_detect())  
 *    {
 *        // ... 处理按键逻辑 ...
 *    }
 * 
 * ================================
 * 2. 功能特性
 * ================================
 * 
 * ✓ GPIO中断驱动（不轮询，不阻塞）
 * ✓ 硬件防抖处理（可配置去抖时间）
 * ✓ 短按/长按/释放事件检测
 * ✓ 回调函数接口（易于集成）
 * ✓ 中断使能/禁用控制
 * ✓ 可注册新的回调函数
 * 
 * ================================
 * 3. 配置参数
 * ================================
 * 
 * 在 app_key.c 中可调整的参数：
 * 
 *   KEY_DEBOUNCE_TIME_MS      = 20     // 防抖时间（毫秒）
 *   KEY_LONG_PRESS_TIME_MS    = 1000   // 长按检测时间阈值（毫秒）
 *   GPIO_KEY_PIN              = 0x32   // GPIO管脚定义（P5.2）
 * 
 * ================================
 * 4. GPIO驱动依赖
 * ================================
 * 
 * 本模块需要GPIO驱动支持以下接口：
 * 
 *   - gpio_config(pin, direction, pull_mode)
 *   - gpio_get_input(pin)
 *   - gpio_int_enable(pin, trigger_mode)
 *   - gpio_int_disable(pin)
 *   - gpio_int_callback_register(pin, callback)
 * 
 * 如果GPIO驱动不支持这些接口，需要相应修改app_key.c的实现。
 * 
 * ================================
 * 5. 与现有代码的关系
 * ================================
 * 
 * - 完全替代 key_press_detect() 轮询方式
 * - 不占用主循环时间
 * - 可配合 rwip_schedule() 使用
 * - 不阻塞BLE任务处理
 * 
 * ================================
 * 6. 故障排查
 * ================================
 * 
 * 问题：按键事件没有被触发
 * 解决：
 *   1. 检查GPIO中断是否正确配置
 *   2. 检查回调函数是否正确注册
 *   3. 检查GPIO_KEY_PIN是否正确
 *   4. 查看UART打印的[KEY]消息确认状态机状态
 * 
 * 问题：误触发或抖动
 * 解决：增加KEY_DEBOUNCE_TIME_MS的值
 * 
 * ================================
 * 7. 示例集成代码
 * ================================
 * 
 * 在 app.c 中添加：
 * 
 * void app_key_event_handler(key_event_t event)
 * {
 *     switch (event)
 *     {
 *         case KEY_EVENT_SHORT_PRESS:
 *             uart_printf("Toggle advertising\r\n");
 *             appm_start_advertising();
 *             break;
 *         
 *         case KEY_EVENT_LONG_PRESS:
 *             uart_printf("Enter pairing mode\r\n");
 *             // 启动配对模式
 *             break;
 *         
 *         case KEY_EVENT_RELEASE:
 *             break;
 *     }
 * }
 * 
 * 在 main.c 中修改：
 * 
 * void enter_normal_app_mode(void)
 * {
 *     // 初始化按键中断处理
 *     app_key_init(app_key_event_handler);
 *     
 *     while(1)
 *     {
 *         // schedule all pending events
 *         rwip_schedule();
 *         
 *         // 删除轮询代码
 *         // if(key_press_detect()) { ... }
 *         
 *         oad_updating_user_section_pro();
 *         
 *         GLOBAL_INT_DISABLE();
 *         // ...
 *     }
 * }
 * 
 ****************************************************************************************
 */
