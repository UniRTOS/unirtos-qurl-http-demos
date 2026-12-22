/*****************************************************************/ /**
* @file qurl_http_auth_demo.c
* @brief
* @author harry.li@quectel.com
* @date 2025-08-18
*
* @copyright Copyright (c) 2023 Quectel Wireless Solution, Co., Ltd.
* All Rights Reserved. Quectel Wireless Solution Proprietary and Confidential.
*
* @par EDIT HISTORY FOR MODULE
* <table>
* <tr><th>Date <th>Version <th>Author <th>Description
* <tr><td>2025-05-7 <td>1.0 <td>harry.li <td> Init
* </table>
**********************************************************************/

#include "qosa_sys.h"
#include "qosa_def.h"
#include "qosa_log.h"
#include "qurl.h"
#if (defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
#include "qosa_wlan.h"
#endif
#include "unirtos_app_init_registry.h"

#define QOS_LOG_TAG                    LOG_TAG

#define UNIR_HTTP_DEMO_TASK_STACK_SIZE 4096
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
#define UNIR_HTTP_DEMP_PDPID           1
#endif


#if (defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 

static qosa_sem_t  wifi_sem = QOSA_NULL;

static void qurl_http_wifi_event_cb(void *param)
{
    qosa_wlan_event_msg_t  *event_info = (qosa_wlan_event_msg_t *)param;

    switch(event_info->event)
    {
    case QOSA_WLAN_EVT_STA_CONNECTED:
        {
            QLOGI("wlan connected!\n");
        }
        break;
    case QOSA_WLAN_EVT_STA_GOT_IP:
        {
            QLOGI("wlan got ip!\n");
            QLOGI("wifi_sem=%p\n", wifi_sem);
            if(wifi_sem != QOSA_NULL)
                qosa_sem_release(wifi_sem);
        }
        break;
    case QOSA_WLAN_EVT_STA_DISCONNECTED:
        {
            QLOGI("wlan disconnected!\n");            
        }
        break;
    case QOSA_WLAN_EVT_STA_PASSWORD_WRONG:
    case QOSA_WLAN_EVT_STA_NO_AP_FOUND:
    case QOSA_WLAN_EVT_STA_CONNECT_FAILED:
        {
            QLOGI("wlan connect failed!\n");
        }
        break;
    default:
        break;
    }
}
static int qurl_http_wifi_active(void)
{
    qosa_wlan_network_t  wlan_cfg = {0};
    qosa_wlan_sta_config_t sta_cfg = {0};
    qosa_wlan_driver_init();

    sta_cfg.dhcp_enabled = QOSA_TRUE;    
    qosa_memcpy(sta_cfg.ssid, "cbq666", qosa_strlen("cbq666"));
    qosa_memcpy(sta_cfg.pwd, "12345678", qosa_strlen("12345678"));
    sta_cfg.ip.ipv4.addr_type = QOSA_WLAN_ADDR_TYPE_DHCP;

    wlan_cfg.mode = QOSA_WLAN_MODE_STA;
    wlan_cfg.sta_cfg = &sta_cfg;
    
    qosa_wlan_register_status_cb(qurl_http_wifi_event_cb);

    qosa_wlan_start(&wlan_cfg);
    
    return 0;
}
#endif
static long qurl_http_app_w_cb(char *buf, long size, void *arg)
{
    QOSA_UNUSED(arg);

    QLOGD("size=%d,%s", size, buf);
    return size;
}

/**
 * @brief Initialize HTTP Authentication Application
 * @details This function demonstrates how to use the qurl library for HTTP basic authentication requests
 * @param None
 * @return qurl_ecode_t Returns QURL_OK for success, other values indicate failure
 */
static void qurl_http_app_auth(void)
{
    qurl_ecode_t ret = QURL_OK;
    qurl_core_t  core = QOSA_NULL;

    // Initialize global qurl environment
    qurl_global_init();
    /* Create qurl core handle */
    ret = qurl_core_create(&core);
    if (ret != QURL_OK)
    {
        QLOGE("%x", ret);
    }
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
    // Set network ID (PDP context ID)
    qurl_core_setopt(core, QURL_OPT_NETWORK_ID, UNIR_HTTP_DEMP_PDPID);
#endif
    // Configure as HTTP GET method
    qurl_core_setopt(core, QURL_OPT_HTTP_GET, 1L);
    /* Authentication */
    /* Set target URL, using httpbin.org's basic-auth test interface */
    ret = qurl_core_setopt(core, QURL_OPT_URL, "http://httpbin.org/basic-auth/test/123");
    if (ret != QURL_OK)
    {
        QLOGE("%x", ret);
    }

    /* Configure HTTP basic authentication parameters */
    // Configure authentication method as no authentication and basic authentication, HTTP will first attempt no authentication connection, if failed will then try basic authentication
    //ret = qurl_core_setopt(core, QURL_OPT_HTTP_AUTH, QURL_HTTP_AUTH_ONLY | QURL_HTTP_AUTH_BASIC);
    // Configure basic authentication
    ret = qurl_core_setopt(core, QURL_OPT_HTTP_AUTH, QURL_HTTP_AUTH_BASIC);
    /* Configure username */
    ret = qurl_core_setopt(core, QURL_OPT_USERNAME, "test");
    /* Configure password */
    ret = qurl_core_setopt(core, QURL_OPT_PASSWORD, "123");

    /* Set response header callback function */
    ret = qurl_core_setopt(core, QURL_OPT_WRITE_CB, qurl_http_app_w_cb);

    /* Execute HTTP request */
    ret = qurl_core_perform(core);
    if (ret != QURL_OK)
    {
        QLOGE("%x", ret);
    }

    /* Release qurl core handle resources */
    ret = qurl_core_delete(core);
    if (ret != QURL_OK)
    {
        QLOGE("%x", ret);
    }

    return;
}

static void qurl_http_app_auth_init(void *argv)
{
    qosa_task_sleep_sec(10);
#if (defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
    
    qosa_sem_create(&wifi_sem, 0);
    QOSA_ASSERT(wifi_sem != QOSA_NULL);
    QLOGI("wifi_sem=%p\n", wifi_sem);
    if(qurl_http_wifi_active() != 0)
    {
        QLOGE("wlan error");
        return;
    }
    qosa_sem_wait(wifi_sem, QOSA_WAIT_FOREVER);
    QLOGI("wlan actived!\n");
#endif
    qurl_http_app_auth();
}

void unir_qurl_http_auth_demo_init(void)
{
    int         err = 0;
    qosa_task_t http_task = QOSA_NULL;

    err = qosa_task_create(&http_task, UNIR_HTTP_DEMO_TASK_STACK_SIZE, QOSA_PRIORITY_NORMAL, "http_auth_demo", qurl_http_app_auth_init, QOSA_NULL);
    if (err != QOSA_OK)
    {
        QLOGE("task create error");
        return;
    }
}

UNIRTOS_APP_EXPORT(361, "qurl_http_auth_demo", unir_qurl_http_auth_demo_init);