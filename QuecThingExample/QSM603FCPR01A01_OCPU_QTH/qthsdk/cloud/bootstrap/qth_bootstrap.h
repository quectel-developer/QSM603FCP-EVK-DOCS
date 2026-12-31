/*************************************************************************
 * @file qth_bootstrap.h
 * @brief Unified domain bootstrap component public types and API (L0 declarations).
 *
 * One GET (mcc + serviceTypes + endpointType) fetches all required service domains,
 * cached per item with a persistent source flag; manual config wins, MCC change
 * invalidates AUTO items only. Cellular and WiFi share this component.
 *
 * @note Public enums/callback/OpenCPU prototypes are always visible so the compiled-out
 *       stub (CONFIG_CLOUD_ENABLE_BOOTSTRAP=0) can define the APIs returning DISABLED.
 *       Internal types and internal APIs are gated by CONFIG_CLOUD_ENABLE_BOOTSTRAP.
 *       Declaration only at L0 (T-002); framework/stubs T-005 (L1), impl T-010~T-013 (L2).
 *       Depends only on public types/config macro/error codes; no config/DMP business headers.
 * @copyright Copyright (c) 2026 Quectel Wireless Solutions Co., Ltd. All rights reserved.
 *************************************************************************/

#ifndef __QTH_BOOTSTRAP_H__
#define __QTH_BOOTSTRAP_H__

#include "qhal_types.h"
#include "quos_time.h"

/*
 * NETWORK=0: the SDK does not own or manage the external network (host OS or an
 * application-managed stack). Bootstrap then treats the network as always up:
 * Qth_coreStart() calls Qth_bsNotifyNetUp() and no adapter event is required.
 * A NETWORK=0 product that still drives adapters itself can override this to 0
 * in its SDK config to keep pure event-driven gating.
 */
#if (1 == CONFIG_CLOUD_ENABLE_BOOTSTRAP)
#ifndef CONFIG_CLOUD_ENABLE_BS_NET_ALWAYS_ON
#if (0 == CONFIG_CLOUD_ENABLE_NETWORK)
#define CONFIG_CLOUD_ENABLE_BS_NET_ALWAYS_ON 1
#else
#define CONFIG_CLOUD_ENABLE_BS_NET_ALWAYS_ON 0
#endif
#endif
#endif /* CONFIG_CLOUD_ENABLE_BOOTSTRAP */

#ifdef __cplusplus
extern "C"
{
#endif

    /* ===================== Public types (always visible) ===================== */

    /** @brief Service type; enum value doubles as address slot index and service bitmap bit order. */
    typedef enum
    {
        QTH_BS_SERVICE_MQTT  = 0, /**< MQTT, participates when enabled this period. */
        QTH_BS_SERVICE_AI_WS = 1, /**< AI WebSocket, participates when enabled this period. */

        QTH_BS_SERVICE_MAX,          /**< Service ID/count upper bound; append-only, grows with new services. */
        QTH_BS_SERVICE_GROUP = 0xFF  /**< Event-only whole-group marker; NOT a valid service ID or bit. */
    } Qth_bsService_e;

    /** @brief Service bitmap type; must be wide enough for QTH_BS_SERVICE_MAX. */
    typedef quint16_t Qth_bsServiceMask_t;

    /** @brief Address source, consistent with the persisted manual-source bit. */
    typedef enum
    {
        QTH_BS_SOURCE_AUTO   = 0, /**< Auto bootstrap source, subject to MCC-change invalidation. */
        QTH_BS_SOURCE_MANUAL = 1  /**< Manual source, preserved across MCC change. */
    } Qth_bsSource_e;

    /** @brief Bootstrap public event; does NOT imply MQTT auth or AI session established. */
    typedef enum
    {
        QTH_BS_EVENT_READY        = 0, /**< In-scope addresses transitioned from not-ready to all available. */
        QTH_BS_EVENT_ADDR_UPDATED = 1, /**< A service address config was actually updated. */
        QTH_BS_EVENT_ADDR_CLEARED = 2, /**< A service address config was actually cleared. */
        QTH_BS_EVENT_QUERY_FAILED = 3, /**< This query failed; result carries the error code. */
        QTH_BS_EVENT_RESET_DONE   = 4  /**< Reset cleanup terminal; result OPRT_OK = participant change saved, safe to reboot;
                                            other = stay RESET-frozen, must NOT reboot. service = QTH_BS_SERVICE_GROUP. */
    } Qth_bsEvent_e;

    /**
     * @brief Bootstrap event callback invoked on the SDK thread.
     * @param[in] event Event type.
     * @param[in] service Single service for UPDATED/CLEARED; QTH_BS_SERVICE_GROUP for READY/QUERY_FAILED/RESET_DONE.
     * @param[in] result Event result; carries the error code on failure.
     * @note Runs OUTSIDE the cloud configuration lock; may call Get for the current value, must NOT sleep or poll-wait.
     */
    typedef void (*Qth_bsEventCb_f)(
        Qth_bsEvent_e event,
        Qth_bsService_e service,
        oprt_ret result);

    /* ===================== OpenCPU API (synchronous configuration while stopped) ===================== */

    /**
     * @brief Synchronously set the MCC fallback source.
     * @param[in] mcc Mobile country code, range 100..999.
     * @retval OPRT_OK RAM effective and necessary save/notify request succeeded (Flash still async).
     * @retval OPRT_QTH_BS_BUSY Zero modification (revision conflict); caller retries later, not cached.
     * @retval OPRT_QTH_BS_RESETTING Rejected by CLEAR/RESET freeze, not queued.
     * @retval OPRT_INVALID_PARM mcc out of range.
     * @retval OPRT_QTH_BS_NOT_INIT Core init not complete.
     * @retval OPRT_QTH_BS_DISABLED Bootstrap compiled out.
     * @retval OPRT_QTH_CONFIG_NOT_ALLOW_MOD Start has closed external configuration until Stop.
     * @note Runs on a blockable thread, not ISR. On post-transaction save/notify failure RAM may already
     *       be effective; caller should re-read rather than assume rollback.
     *       Call serially after full initialization, before Start or after coreStop/devStop returns OK.
     *       Do not race lifecycle calls. These RAM updates are not atomic with background saves.
     */
    oprt_ret Qth_bootstrapSetMcc(quint16_t mcc);

    /**
     * @brief Synchronously set the normalized bootstrap host[:port].
     * @param[in] hostPort Domain[:port] string; optional http:// or https:// prefix; domain <=63B,
     *                     port optional 1..65535 when present.
     * @retval OPRT_OK RAM effective and necessary save/notify request succeeded.
     * @retval OPRT_QTH_BS_BUSY Zero modification; caller retries later.
     * @retval OPRT_QTH_BS_RESETTING Rejected by freeze.
     * @retval OPRT_QTH_BS_INVALID_URL Malformed host[:port] or unsupported scheme.
     * @retval OPRT_INVALID_PARM NULL pointer.
     * @retval OPRT_QTH_BS_NOT_INIT Core init not complete.
     * @retval OPRT_QTH_BS_DISABLED Bootstrap compiled out.
     * @retval OPRT_QTH_CONFIG_NOT_ALLOW_MOD Start has closed external configuration until Stop.
     * @note Empty config falls back to the compile-time default host. Explicit scheme selects the
     *       query protocol exactly like Qth_configSetServer (http/https accepted on any build);
     *       no scheme follows CONFIG_KERNEL_ENABLE_TLS. An omitted port uses the HTTP/HTTPS
     *       default 80/443 in Quos_httpRequest. Blockable thread, not ISR.
     *       External configuration is allowed before Start or after a successful Stop, not while running.
     */
    oprt_ret Qth_bootstrapSetHost(const char *hostPort);

    /**
     * @brief Synchronously set a service address and mark MANUAL source.
     * @param[in] service Target service from the current compile-time service table.
     * @param[in] url Address string; length limited by the service table maxUrlLen (MQTT 63, AI_WS 64).
     * @retval OPRT_OK RAM effective (MANUAL set) and necessary save/notify request succeeded.
     * @retval OPRT_QTH_BS_BUSY Zero modification (revision conflict or MQTT involved in DMPSET); caller retries later.
     * @retval OPRT_QTH_BS_RESETTING Rejected by freeze.
     * @retval OPRT_QTH_BS_INVALID_URL Malformed/over-length URL or protocol not whitelisted.
     * @retval OPRT_INVALID_PARM NULL url or a service absent from the current compile-time service table.
     * @retval OPRT_QTH_BS_NOT_INIT Core init not complete.
     * @retval OPRT_QTH_BS_DISABLED Bootstrap compiled out.
     * @retval OPRT_QTH_CONFIG_NOT_ALLOW_MOD Start has closed external configuration until Stop.
     * @note Blockable thread, not ISR. Manual address survives MCC change.
     *       External configuration is allowed before Start or after a successful Stop, not while running.
     */
    oprt_ret Qth_bootstrapSetAddr(Qth_bsService_e service, const char *url);

    /**
     * @brief Read the current service address and source under the cloud configuration lock.
     * @param[in] service Target service.
     * @param[out] url Buffer for the address, at least 65B; empty string when not set.
     * @param[out] source Optional source output (AUTO/MANUAL); may be NULL.
     * @retval OPRT_OK Got complete address/source.
     * @retval OPRT_QTH_BS_NOT_READY Address empty or frozen; retry later.
     * @retval OPRT_INVALID_PARM NULL url or out-of-range service.
     * @retval OPRT_QTH_BS_NOT_INIT Core init not complete.
     * @retval OPRT_QTH_BS_DISABLED Bootstrap compiled out.
     * @note Reads real config RAM (no Flash read, no network) under a cloud-only mutex, not the
     *       background save mutex. Blockable thread, not ISR. Safe to call inside the event callback.
     */
    oprt_ret Qth_bootstrapGetAddr(Qth_bsService_e service, char *url, Qth_bsSource_e *source);

    /**
     * @brief Synchronously clear only the MANUAL item of a service, restoring auto bootstrap.
     * @param[in] service Target service.
     * @retval OPRT_OK MANUAL cleared, or AUTO/empty-no-bit item idempotent success (no delete/save/reconnect).
     * @retval OPRT_QTH_BS_BUSY Zero modification (MQTT involved in DMPSET); caller retries later.
     * @retval OPRT_QTH_BS_RESETTING Rejected by freeze.
     * @retval OPRT_INVALID_PARM Out-of-range service.
     * @retval OPRT_QTH_BS_NOT_INIT Core init not complete.
     * @retval OPRT_QTH_BS_DISABLED Bootstrap compiled out.
     * @retval OPRT_QTH_CONFIG_NOT_ALLOW_MOD Start has closed external configuration until Stop.
     * @note Does NOT clear AUTO cache and does NOT lift same-input penalty. Ordinary device reset
     *       preserves all bootstrap items; only Qth_configClear (factory reset) clears them.
     *       Blockable thread, not ISR. External configuration is allowed before Start or after a
     *       successful Stop, not while running. RESET/CLEAR freeze still rejects modifications.
     */
    oprt_ret Qth_bootstrapClearAddr(Qth_bsService_e service);

    /**
     * @brief Register/unregister the bootstrap event callback (under cloud configuration lock, pointer copy only).
     * @param[in] cb Callback invoked on SDK thread outside the lock; NULL unregisters.
     * @retval OPRT_OK Callback pointer updated.
     * @retval OPRT_QTH_BS_NOT_INIT Core init not complete.
     * @retval OPRT_QTH_BS_DISABLED Bootstrap compiled out.
     * @note Callback must not sleep/poll-wait; may call Get. Blockable thread, not ISR.
     */
    oprt_ret Qth_bootstrapSetEventCb(Qth_bsEventCb_f cb);

    /**
     * @brief Per-service submit guard registered by the owning module.
     * @return TRUE when the module is busy; bootstrap returns BUSY with zero modification.
     * @note Invoked outside the cloud configuration lock, on a blockable thread; must not re-enter bootstrap APIs.
     */
    typedef qbool (*Qth_bsServiceGuard_f)(void *arg);

    /**
     * @brief Per-service real-address-change observer registered by the owning module.
     * @param[in] service Changed service; arg is the pointer supplied at registration.
     * @note Invoked once per coalesced committed address change on the SDK thread outside the cloud
     *       configuration lock; must not block or re-enter bootstrap APIs. Call GetAddr for the latest value.
     */
    typedef void (*Qth_bsServiceChanged_f)(Qth_bsService_e service, void *arg);

    /**
     * @brief Register/unregister a per-service submit guard (under cloud configuration lock, pointer copy only).
     * @param[in] service Target service; QTH_BS_SERVICE_GROUP and out-of-range values are rejected.
     * @param[in] guard Guard callback; NULL unregisters.
     * @param[in] arg Borrowed context passed to the guard.
     * @retval OPRT_OK Guard pointer updated.
     * @retval OPRT_INVALID_PARM Invalid service or service not enabled in the current table.
     * @retval other Cloud mutex error or OPRT_QTH_BS_NOT_INIT when config is not initialized.
     * @note Typically called by a module before Start; replacing a guard while running is allowed but
     *       an in-flight copied pointer may still be invoked.
     */
    oprt_ret Qth_bootstrapSetServiceGuard(Qth_bsService_e service,
                                          Qth_bsServiceGuard_f guard,
                                          void *arg);

    /**
     * @brief Register/unregister a per-service address-change callback (pointer copy only).
     * @param[in] service Target service; QTH_BS_SERVICE_GROUP and out-of-range values are rejected.
     * @param[in] cb Changed callback; NULL unregisters.
     * @param[in] arg Borrowed context passed to the callback.
     * @retval OPRT_OK Callback pointer updated.
     * @retval OPRT_INVALID_PARM Invalid service or service not enabled in the current table.
     * @retval other Cloud mutex error or OPRT_QTH_BS_NOT_INIT when config is not initialized.
     * @note The callback reports "address value changed or cleared", not every config revision.
     *       It runs on the SDK thread outside the cloud lock; heavy work must be posted to a workq.
     *       Registration after Start only observes subsequent changes; read GetAddr first.
     */
    oprt_ret Qth_bootstrapSetServiceChangedCb(Qth_bsService_e service,
                                              Qth_bsServiceChanged_f cb,
                                              void *arg);

    /**
     * @brief MCC provider registered by the LTE/platform adaptation layer.
     * @return Current serving MCC (100..999), 0 when no such source is available.
     * @note Invoked outside the cloud configuration lock on the SDK thread; must be a non-blocking leaf.
     */
    typedef quint16_t (*Qth_bsMccProvider_f)(void);

    /**
     * @brief Register/unregister the LTE/platform MCC provider (under cloud configuration lock, pointer copy only).
     * @param[in] provider Provider callback; NULL unregisters.
     * @retval OPRT_OK Provider updated.
     * @retval other Cloud mutex error or OPRT_QTH_BS_NOT_INIT when config is not initialized.
     * @note WiFi MCC uses the config public getter, not this provider; provider is the fallback
     *       source between WiFi MCC and application SetMcc.
     */
    oprt_ret Qth_bootstrapSetMccProvider(Qth_bsMccProvider_f provider);

#if (1 == CONFIG_CLOUD_ENABLE_BOOTSTRAP)

    /**
     * @brief Bounded RAM access callback under the bootstrap cloud mutex.
     * @param[in,out] arg Caller-owned context, borrowed until return.
     * @return Operation result; validate before the first write, no automatic rollback.
     * @note No alloc/log/network/save/events or config re-entry. This lock does NOT exclude DSKV saves.
     */
    typedef oprt_ret (*Qth_bsConfigCb_f)(void *arg);

    /**
     * @brief Execute a bounded RAM operation under the cloud configuration mutex.
     * @param[in] cb Non-NULL callback; must not re-enter config/DSKV APIs.
     * @param[in,out] arg Borrowed callback context.
     * @return Callback or mutex error; NOT_INIT before config KV registration.
     * @note Running-state persistent writes belong to the SDK thread. Stopped-state application writes may
     *       overlap DSKV serialization; the resulting power-loss risk is explicitly accepted.
     */
    oprt_ret Qth_bsConfigAccess(Qth_bsConfigCb_f cb, void *arg);

    /**
     * @brief Close the external setter window and enable bootstrap processing.
     * @return OPRT_OK on success; RESETTING when frozen, NOT_INIT or actual cloud mutex error on failure.
     * @note Called at the beginning of coreStart; RESET/CLEAR freeze still rejects Start.
     */
    oprt_ret Qth_bsStart(void);

    /**
     * @brief Reopen the external setter window and invalidate in-flight bootstrap work.
     * @return OPRT_OK on success; NOT_INIT or actual cloud mutex error on failure.
     * @note Called by coreStop; HTTP cancellation is deferred to the SDK worker, including across
     *       a rapid restart. Does not stop the kernel scheduler, wait for callbacks, or clear a freeze.
     */
    oprt_ret Qth_bsStop(void);

    /**
     * @brief Synchronously set the MCC fallback on the SDK thread.
     * @param[in] mcc Mobile country code, 100..999.
     * @return Same validation/commit/save errors as the external API, without its running-state gate.
     * @note Internal only; not an application-thread bypass for the running-state restriction.
     */
    oprt_ret Qth_bsSetMcc(quint16_t mcc);

    /**
     * @brief Synchronously set the bootstrap host on the SDK thread.
     * @param[in] hostPort Borrowed host string, normalized and copied before return.
     * @return Same validation/commit/save errors as the external API, without its running-state gate.
     * @note Internal only; runtime application threads must not call this entry.
     */
    oprt_ret Qth_bsSetHost(const char *hostPort);

    /**
     * @brief Synchronously commit a manual service address on the SDK thread.
     * @param[in] service MQTT or AI_WS.
     * @param[in] url Borrowed address, validated and copied before return.
     * @return Same validation/commit/save errors as the external API, without its running-state gate.
     * @note Used by provisioning; no asynchronous command queue or completion protocol.
     */
    oprt_ret Qth_bsSetAddr(Qth_bsService_e service, const char *url);

    /**
     * @brief Synchronously clear a manual service address on the SDK thread.
     * @param[in] service MQTT or AI_WS.
     * @return Same validation/commit/save errors as the external API, without its running-state gate.
     * @note Internal only; AUTO items remain unchanged.
     */
    oprt_ret Qth_bsClearAddr(Qth_bsService_e service);

    /* ===================== Internal types (CONFIG gated) ===================== */

    /** @brief Query failure class, selects backoff or parameter-block strategy. */
    typedef enum
    {
        QTH_BS_FAIL_NONE  = 0, /**< No query failure recorded. */
        QTH_BS_FAIL_FAST  = 1, /**< Recoverable error (network/timeout), fast backoff. */
        QTH_BS_FAIL_SLOW  = 2, /**< Service config or invalid response error, slow backoff. */
        QTH_BS_FAIL_PARAM = 3  /**< Parameter error, blocked until full effective input changes. */
    } Qth_bsFailClass_e;

    /** @brief MQTT endpoint type, same source as BLE advertising flags. */
    typedef enum
    {
        QTH_ENDPOINT_NONE    = 0, /**< No valid endpoint, cannot be used for a request containing MQTT. */
        QTH_ENDPOINT_TCP     = 1, /**< Maps to cloud endpointType=tcp. */
        QTH_ENDPOINT_TCP_PSK = 2, /**< Maps to cloud endpointType=psk. */
        QTH_ENDPOINT_TLS     = 3, /**< Maps to cloud endpointType=tls. */
        QTH_ENDPOINT_CER     = 4  /**< Maps to cloud endpointType=cer. */
    } Qth_endpointType_e;

    /** @brief Freeze reason, replaces a single frozen boolean in config layer; no new persisted item. */
    typedef enum
    {
        QTH_BS_FREEZE_NONE  = 0, /**< Not frozen, normal guarded read/modify allowed. */
        QTH_BS_FREEZE_CLEAR = 1, /**< App whole-region clear freeze; SDK unfreezes after logical cancel + cleanup. */
        QTH_BS_FREEZE_RESET = 2  /**< SDK reset freeze; takes priority over CLEAR, cannot be overridden/unfrozen by it. */
    } Qth_bsFreeze_e;

    /** @brief Bootstrap runtime state; migrated only by the SDK scheduling thread. */
    typedef enum
    {
        QTH_BS_IDLE          = 0, /**< No request in flight; evaluate missing items when network/MCC ready. */
        QTH_BS_QUERYING      = 1, /**< A GET is in flight, 10000ms logical deadline. */
        QTH_BS_BACKOFF       = 2, /**< Waiting a sampled backoff window; deadline is the sole criterion. */
        QTH_BS_PARAM_BLOCKED = 3  /**< Parameter error blocked; no retry until effective input changes. */
    } Qth_bsState_e;

    /** @brief Full effective request input; scope fixed at compile time, no separate scope copy. */
    typedef struct
    {
        quint16_t mcc;                  /**< Current effective MCC, range 100..999. */
        Qth_bsServiceMask_t missingMask; /**< Missing-service bitmap, bit order matches Qth_bsService_e. */
        quint8_t  endpointType;         /**< Valid endpoint when MQTT is missing, otherwise fixed 0xFF. */
        char      host[81];             /**< Normalized bootstrap host:port, capacity includes trailing NUL. */
    } Qth_bsInput_t;

    /** @brief Bootstrap context, 14 direct fields (17 leaves after expanding queryInput). Single static instance. */
    typedef struct
    {
        qbool             init;           /**< TRUE only after dependency check, event and task registration all succeed. */
        Qth_bsState_e     state;          /**< Current state, migrated only by the SDK thread. */
        void             *httpFd;         /**< Kernel-owned operable HTTP handle; cleared to NULL on logical delete. */
        Quos_systick_t    deadline;       /**< Request deadline in QUERYING or backoff deadline in BACKOFF (mutually exclusive). */
        Qth_bsInput_t     queryInput;     /**< Last query input; also the penalty fingerprint comparison basis. */
        quint32_t         queryRevision;  /**< Config revision the query corresponds to; rejects commits on stale config. */
        quint16_t         checkedMcc;     /**< MCC whose AUTO invalidation check completed this run; 0 = not yet done. */
        quint8_t          fastStage;      /**< FAST backoff stage, 0 initial, increments to cap 4; no mod-6 / 2W yield. */
        Qth_bsFailClass_e lastFail;       /**< Last recorded query failure class. */
        oprt_ret          lastError;      /**< Last recorded error code, for error notification and diagnostics. */
        Qth_bsEventCb_f   eventCb;        /**< App-registered callback; read/written under cloud configuration lock, NULL = unregistered. */
        qbool             readyNotified;  /**< Whether READY already sent for the current ready phase, avoids duplicate notify. */
        quint8_t          netMask;        /**< Network bitmap: bit0=WiFi, bit1=LTE, bit2=ETH; any bit set means online. */
        qbool             netUpPending;   /**< Network-up notification awaiting worker BACKOFF reset, under cloud configuration lock. */
        Qth_bsServiceMask_t changedPendingMask; /**< Per-service address-change intents awaiting worker callback dispatch, under cloud configuration lock. */
    } Qth_bsCtx_t;

    /**
     * @brief Internal temporary config snapshot, a call-stack copy, NOT held long-term in ctx.
     * @note URL slots are indexed by Qth_bsService_e; entries absent from the compile-time service
     *       table stay empty. wifiMcc/freezeReason are read-only inputs, as are started/stopPending;
     *       Commit must not accept caller-forged values.
     */
    typedef struct
    {
        char           url[QTH_BS_SERVICE_MAX][65]; /**< Address indexed by service enum; each <=64B. */
        Qth_bsServiceMask_t manualBits; /**< Manual-source bitmap; service bit set = MANUAL. */
        quint16_t      apiMcc;       /**< App-set MCC fallback source, 0 = unset. */
        quint16_t      lastMcc;      /**< MCC at last successful auto-address commit, 0 = no record. */
        quint16_t      wifiMcc;      /**< WiFi MCC or registered LTE/platform provider MCC, read-only input, 0 = no such source. */
        char           host[81];     /**< Bootstrap server config; empty string uses default host, capacity includes NUL. */
        quint32_t      revision;     /**< Snapshot config generation; Commit validates conflict against it and back-fills committed generation. */
        Qth_bsFreeze_e freezeReason; /**< Current freeze reason, read-only state, cannot be forged via candidate snapshot. */
        qbool          started;      /**< Runtime processing enabled; read-only lifecycle input. */
        qbool          stopPending;  /**< SDK worker still needs to cancel pre-Stop HTTP work; read-only. */
    } Qth_bsStoreSnapshot_t;

    /* ===================== Internal API (cross-module, CONFIG gated) ===================== */

    /**
     * @brief Initialize bootstrap; idempotent on repeat init.
     * @retval OPRT_OK Init succeeded (or already initialized; live channel not cleared).
     * @retval other Any read-back/task/event registration error propagated; core must not continue startup.
     * @note Called by core after config init, with socketTask registered before the bootstrap worker.
     *       Sets init=TRUE only after all steps succeed; half-registered callback/worker inert while init=FALSE.
     */
    oprt_ret Qth_bootstrapInit(void);

    /**
     * @brief Cancel in-flight HTTP after freeze, on the SDK thread (reset cleanup).
     * @retval OPRT_OK Logical termination only (no operable channel, old query invalidated); NOT physical free.
     * @retval other Actual cancel error; caller must report FAILED, not clear config, not reset.
     * @note Called by network reset cleanup after Freeze(RESET). Does not wait for HTTP node free.
     */
    oprt_ret Qth_bootstrapPrepareReset(void);

    /**
     * @brief Notify bootstrap that the external network is up or assumed online.
     * @retval OPRT_OK Notification latched; worker clears BACKOFF and re-evaluates.
     * @retval OPRT_QTH_BS_NOT_INIT Bootstrap not initialized.
     * @note Any thread; sets the pending bit under the cloud configuration lock and wakes the worker.
     *       Idempotent. Used by Qth_coreStart when CONFIG_CLOUD_ENABLE_BS_NET_ALWAYS_ON=1
     *       and by the DMP-connect recovery edge.
     */
    oprt_ret Qth_bsNotifyNetUp(void);

    /**
     * @brief Reset cleanup participant hook: SDK thread, after HTTP logical termination succeeded and
     *        BEFORE the Fsync confirmation batch, so one physical commit covers BS + participant.
     * @note Participant performs its own config clears (e.g. WiFi stop + ClearWifiInfo).
     *       Ordinary reset preserves all domain config (3.2.0); only Qth_configClear clears it.
     *       Must not block, reboot, or re-enter the reset cleanup API. NULL = no participant.
     */
    typedef void (*Qth_bsResetPreSaveCb_f)(void);

    /**
     * @brief Reset cleanup terminal callback, SDK thread.
     * @param[in] result OPRT_OK = participant change physically saved, orchestrator may reboot;
     *                   other = actual error, stay RESET-frozen, must NOT reboot.
     */
    typedef void (*Qth_bsResetDoneCb_f)(oprt_ret result);

    /**
     * @brief Start/re-trigger the bootstrap reset cleanup step machine (any thread).
     *        Synchronously Freeze(RESET); then a 100ms swTimer on the SDK thread drives:
     *        PrepareReset -> preSave(once per boot) -> Fsync(<=3 @100ms) -> done
     *        + QTH_BS_EVENT_RESET_DONE. Ordinary reset does NOT clear domain config (3.2.0).
     *        Any failure: done(error), stay frozen, no reboot; re-trigger retries cancel/save only.
     * @param[in] preSave Participant hook between PrepareReset and Fsync (NULL allowed).
     * @param[in] done    Terminal callback (NULL allowed; RESET_DONE event always notified).
     * @retval OPRT_OK Freeze accepted and timer started; other = freeze/timer error, not started.
     * @note Callbacks replaced by the latest call; orchestrators must ensure single ownership
     *       per product config (dev owns NETWORK=1&WIFI=1; core hook covers NETWORK=0||WIFI=0).
     */
    oprt_ret Qth_bootstrapResetCleanup(Qth_bsResetPreSaveCb_f preSave, Qth_bsResetDoneCb_f done);

    /** @brief Commit outcome masks, filled by the same-lock commit transaction. */
    typedef struct
    {
        qbool                committed; /**< TRUE when RAM/config actually changed, even if a later DSKV Write fails. */
        Qth_bsServiceMask_t  updated;   /**< Services whose effective config was updated (URL or source). */
        Qth_bsServiceMask_t  cleared;   /**< Services whose non-empty address was cleared. */
        Qth_bsServiceMask_t  changed;   /**< Services whose address value changed or was cleared (callback/DMP intent). */
    } qth_bsCommitResult_t;

    /**
     * @brief Notify already-effective update/clear after config unlock; does not store set commands.
     * @param[in] updated Updated-service bitmap (actually effective).
     * @param[in] cleared Cleared-service bitmap (actually effective).
     * @param[in] changed Services whose address value changed or was cleared; must be a subset of updated|cleared.
     * @retval OPRT_OK Notification posted (or only changed intent latched when all masks 0).
     * @retval other Actual event-post error; already-effective RAM is not rolled back.
     * @note Called by config layer after a committed change, outside the cloud configuration lock. Latches changed
     *       intent before Post; Resumes regardless of Post result. User events notified on SDK thread outside lock.
     */
    oprt_ret Qth_bootstrapOnStoreChanged(Qth_bsServiceMask_t updated,
                                        Qth_bsServiceMask_t cleared,
                                        Qth_bsServiceMask_t changed);

    /* ---- KV/事务内部 API（归属 bootstrap；config 仅暴露共享 SERVERURL 持锁叶子helper） ---- */

    /**
     * @brief Register bootstrap KV items (E7~EA) on the shared DSKV fd; MQTT reuses SERVERURL.
     * @param[in] fd Shared DSKV context from Qth_configGetDsKVFd (config init calls this before Read).
     * @return OPRT_OK on success; registration error propagated (config init must fail).
     */
    oprt_ret Qth_bootstrapKvRegister(void *fd);

    /**
     * @brief Repair dirty manual bits once after config init KV read-back; request save if changed.
     * @note Called by config init on every read exit; errors logged, not fatal to init.
     */
    void Qth_bootstrapReadbackRepair(void);

    /**
     * @brief Consistent read of bootstrap config RAM into a temporary snapshot (~230B stack copy).
     * @param[out] out Snapshot to fill.
     * @return OPRT_OK on success; reads under the cloud configuration lock, independently of DSKV saves.
     */
    oprt_ret Qth_bsSnapshot(Qth_bsStoreSnapshot_t *out);

    /**
     * @brief Commit a candidate snapshot only if revision matches and not frozen.
     * @param[in,out] candidate On success back-fills the actual committed revision.
     * @param[out] result Filled with committed/updated/cleared/changed; required.
     * @return OPRT_OK committed (same-value idempotent, no revision bump/Write);
     *         OPRT_QTH_BS_BUSY zero modification (stopped/cancel pending/revision conflict/DMPSET);
     *         OPRT_QTH_BS_RESETTING frozen; actual DSKV Write error when RAM already changed.
     * @note Sole entry that requests Quos_dsKVWrite; post-transaction Write failure leaves RAM effective
     *       and result->committed TRUE, so callers must still dispatch committed notifications.
     */
    oprt_ret Qth_bsCommit(Qth_bsStoreSnapshot_t *candidate, qth_bsCommitResult_t *result);

    /**
     * @brief Set the freeze reason under the cloud configuration lock and bump revision on real change.
     * @param[in] reason NONE/CLEAR/RESET; RESET takes priority, cannot be overridden by CLEAR/NONE.
     */
    oprt_ret Qth_bsFreeze(Qth_bsFreeze_e reason);

    /**
     * @brief Record a legal explicit platform domain intent (same value also recorded).
     * @note IP-only / invalid DNS combination filtering is the caller's duty (dmpSet).
     */
    oprt_ret Qth_bsMarkTempServer(void);

    /**
     * @brief Invalidate the runtime temp-server intent (whole-region config Clear succeeded).
     */
    void Qth_bsTempIntentInvalidate(void);

    /**
     * @brief Lock-free revision leaf helper after modifying real WiFi MCC under the held cloud configuration lock.
     * @note Caller MUST already hold the cloud configuration mutex; does not re-enter any config/DSKV API.
     */
    void Qth_bsInputChangedLocked(void);

    /**
     * @brief Freeze guard leaf helper for the platform ProductInfoReplace same-lock transaction.
     * @return OPRT_OK unfrozen; OPRT_QTH_BS_RESETTING frozen (caller must return before first write).
     * @note Caller MUST already hold the cloud configuration mutex; no writes, no re-entry.
     */
    oprt_ret Qth_bsFreezeGuardLocked(void);

    /**
     * @brief Apply the BS side of ProductInfoReplace under the held cloud configuration lock (after guard passed).
     * @param[in] urlChanged TRUE when the shared MQTT serverUrl actually changed in this transaction.
     * @note Consumes the temp-server intent into the MANUAL bit; bumps revision on real change.
     *       Caller MUST already hold the cloud configuration mutex and have completed the productInfo memmove.
     *       This direct-write path does not call Qth_bootstrapOnStoreChanged; DMP keeps its existing
     *       SERVER_CHANGE reconnect path. Other direct writers must notify or use SetAddr instead.
     */
    void Qth_bsProductReplaceLocked(qbool urlChanged);

    /** @brief Compile-time default bootstrap host[:port]; empty host config falls back to this
     *         (also the param-17-missing fallback, T-018). */
    #define QTH_BS_DEFAULT_HOST "aiot-bootstrap.quectel.com:443"

#endif /* CONFIG_CLOUD_ENABLE_BOOTSTRAP */

#ifdef __cplusplus
}
#endif

#endif /* __QTH_BOOTSTRAP_H__ */