import {html, LitElement} from "lit"
import {customElement, state} from "lit/decorators.js"
import {_renderOptions, _uintInput} from "../utils/libs.js"
import {elrsState, saveOptionsAndConfig} from "../utils/state.js"
import {postWithFeedback} from "../utils/feedback.js"

const osdItems = [['lq', 'Link quality'], ['rssi', 'RSSI (dBm)'], ['throttle', 'Throttle (CH2)'],
    ['steering', 'Steering (CH1)'], ['battery', 'Battery percentage'], ['battery-warning', 'Low battery warning'],
    ['rssi-warning', 'Low RSSI warning']]

@customElement('rx-options-panel')
class RxOptionsPanel extends LitElement {
    @state() accessor domain
    @state() accessor enableModelMatch
    @state() accessor lockOnFirst
    @state() accessor modelId
    @state() accessor forceTlmOff
    @state() accessor osd
    @state() accessor drive

    createRenderRoot() {
        this.domain = elrsState.options.domain
        this.lockOnFirst = elrsState.options['lock-on-first-connection']
        this.enableModelMatch = elrsState.config.modelid!==undefined && elrsState.config.modelid !== 255
        this.modelId = elrsState.config.modelid===undefined ? 0 : elrsState.config.modelid
        this.forceTlmOff = elrsState.config['force-tlm']
        this.osd = {...elrsState.options['surface-osd']}
        this.drive = {...elrsState.options['surface-drive']}
        this.save = this.save.bind(this)
        return this
    }

    render() {
        return html`
            <div class="mui-panel mui--text-title">Runtime Options</div>
            <div class="mui-panel">
                <p><b>Override</b> options provided when the firmware was flashed. These changes will
                    persist across reboots, but <b>will be reset</b> when the firmware is reflashed.</p>
                <form id='upload_options' method='POST' action="/options">
                    <h2>Surface Drive</h2>
                    <p>Use a three-position AUX switch for disarm, precision and full drive. The throttle
                        processing applies to servo PWM outputs mapped to CH2. Confirm the ESC uses
                        1500 µs neutral, 1000–2000 µs endpoints and a neutral or no-pulse failsafe.</p>
                    <label>Mode switch channel (0 disables)
                        <select
                            @change="${e => this.drive = {...this.drive, 'aux-channel': Number(e.target.value)}}">
                            <option value="0" ?selected="${this.drive['aux-channel'] === 0}">Off</option>
                            ${Array.from({length: 12}, (_, i) => i + 5).map(ch => html`
                                <option value="${ch}" ?selected="${this.drive['aux-channel'] === ch}">CH${ch}</option>
                            `)}
                        </select>
                    </label>
                    ${[
                        ['precision-percent', 'Precision limit (%)', 1, 100],
                        ['forward-start-percent', 'Forward starting output (%)', 0, 40],
                        ['acceleration-ms', 'Forward acceleration time (ms)', 0, 5000]
                    ].map(([key, label, min, max]) => html`
                        <label>${label}
                            <input type="number" min="${min}" max="${max}" required .value="${this.drive[key]}"
                                @change="${e => this.drive = {...this.drive, [key]: e.target.valueAsNumber}}">
                        </label>
                    `)}
                    <h2>Surface DisplayPort OSD</h2>
                    <p>Coordinates start at zero in the top left of the 50 × 20 positioning grid. Throttle shows travel from
                        the center of CH2 (F forward, B reverse).</p>
                    ${osdItems.map(([key, label]) => html`
                        <fieldset>
                            <legend>${label}</legend>
                            <label><input type="checkbox" ?checked="${this.osd[key][0]}"
                                @change="${e => this.setOsdItem(key, 0, e.target.checked)}"> Show</label>
                            <label>Column <input type="number" min="0" max="49" required
                                .value="${this.osd[key][1]}"
                                @change="${e => this.setOsdItem(key, 1, e.target.valueAsNumber)}"></label>
                            <label>Row <input type="number" min="0" max="19" required
                                .value="${this.osd[key][2]}"
                                @change="${e => this.setOsdItem(key, 2, e.target.valueAsNumber)}"></label>
                        </fieldset>
                    `)}
                    <p>Battery percentage is estimated from pack voltage. The default range is for 2S LiPo.</p>
                    <label>Empty pack (mV)
                        <input type="number" min="1" max="${this.osd['full-mv'] - 1}" required
                            .value="${this.osd['empty-mv']}"
                            @change="${e => this.osd = {...this.osd, 'empty-mv': e.target.valueAsNumber}}">
                    </label>
                    <label>Full pack (mV)
                        <input type="number" min="${this.osd['empty-mv'] + 1}" max="60000" required
                            .value="${this.osd['full-mv']}"
                            @change="${e => this.osd = {...this.osd, 'full-mv': e.target.valueAsNumber}}">
                    </label>
                    <br>
                    <label>Low battery threshold (mV, 0 disables)
                        <input type="number" min="0" max="60000" required .value="${this.osd['warning-mv']}"
                            @change="${e => this.osd = {...this.osd, 'warning-mv': e.target.valueAsNumber}}">
                    </label>
                    <label>Low RSSI threshold (dBm, 0 disables)
                        <input type="number" min="-127" max="0" required .value="${this.osd['rssi-warning-dbm']}"
                            @change="${e => this.osd = {...this.osd, 'rssi-warning-dbm': e.target.valueAsNumber}}">
                    </label>
                    <br>

                    <!-- FEATURE:HAS_SUBGHZ -->
                    <div class="mui-select">
                        <select id="domain" @change="${(e) => this.domain = parseInt(e.target.value)}">
                            ${_renderOptions(['AU915','FCC915','EU868','IN866','AU433','EU433','US433','US433-Wide'], this.domain)}
                        </select>
                        <label for="domain">Regulatory domain</label>
                    </div>
                    <!-- /FEATURE:HAS_SUBGHZ -->
                    <h2>Lock on first connection</h2>
                    RF Mode Locking - Default mode is for the RX to cycle through the available RF modes with 5s pauses
                    going from highest to lowest mode and finding which mode the TX is transmitting. This allows the RX to
                    cycle, but once a connection has been established, the Rx will no longer cycle through the RF modes
                    (until it receives a power reset).
                    <br/>
                    <div class="mui-checkbox">
                        <input id="lock" type='checkbox'
                               ?checked="${this.lockOnFirst}"
                               @change="${(e) => {this.lockOnFirst = e.target.checked}}"/>
                        <label for="lock">Lock on first connection</label>
                    </div>
                    <h2>Model Match</h2>
                    Model Match is used to prevent accidentally selecting the wrong model in the handset and flying with an
                    unexpected handset or ELRS configuration. When enabled, Model Match restricts this receiver to only
                    connect fully with the specific Receiver ID below. Set the transmitter's Receiver ID in EdgeTX's model
                    settings, and enable Model Match in the ExpressLRS lua.
                    <br/>
                    <div class="mui-checkbox">
                        <input id="modelMatch" type='checkbox'
                               ?checked="${this.enableModelMatch}"
                               @change="${(e) => {this.enableModelMatch = e.target.checked}}"/>
                        <label for="modelMatch">Enable Model Match</label>
                    </div>
                    ${this.enableModelMatch ? html`
                    <div class="mui-textfield">
                        <input id="modelId" min="0" max="63" type='number' required
                               @change="${(e) => this.modelId = parseInt(e.target.value)}"
                               .value="${this.modelId}"
                               @keypress="${_uintInput}"/>
                        <label for="modelId">Receiver ID (0 - 63)</label>
                    </div>
                    ` : ''}
                    <h2>Force telemetry off</h2>
                    When running multiple receivers simultaneously from the same TX (to increase the number of PWM servo outputs), there can be at most one receiver with telemetry enabled.
                    <br>Enable this option to ignore the "Telem Ratio" setting on the TX and never send telemetry from this receiver.
                    <br/>
                    <div class="mui-checkbox">
                        <input id='force-tlm' name='force-tlm' type='checkbox'
                               ?checked="${this.forceTlmOff}"
                               @change="${(e) => this.forceTlmOff = e.target.checked}"
                        />
                        <label for="force-tlm">Force telemetry OFF on this receiver</label>
                    </div>

                    <button class="mui-btn mui-btn--primary"
                            ?disabled="${!this.checkChanged()}"
                            @click="${this.save}"
                    >
                        Save
                    </button>
                    ${elrsState.options.customised ? html`
                        <button class="mui-btn mui-btn--small mui-btn--danger mui--pull-right"
                                @click="${postWithFeedback('Reset Runtime Options', 'An error occurred resetting runtime options', '/reset?options', null)}"
                        >
                            Reset to defaults
                        </button>
                    ` : ''}
                </form>
            </div>
        `
    }

    setOsdItem(key, index, value) {
        const item = [...this.osd[key]]
        item[index] = value
        this.osd = {...this.osd, [key]: item}
    }

    save(e) {
        e.preventDefault()
        if (!e.currentTarget.form.reportValidity()) return
        const changes = {
            options: {
                // FEATURE: HAS_SUBGHZ
                'domain': this.domain,
                // /FEATURE: HAS_SUBGHZ
                'lock-on-first-connection': this.lockOnFirst,
                'surface-osd': this.osd,
                'surface-drive': this.drive,
            },
            config: {
                'modelid': this.enableModelMatch ? this.modelId : 255,
                'force-tlm': this.forceTlmOff
            }
        }
        saveOptionsAndConfig(changes, () => {
            this.modelId = changes.config.modelid
            return this.requestUpdate()
        })
    }

    checkChanged() {
        let changed = false
        // FEATURE: HAS_SUBGHZ
        changed |= this.domain !== elrsState.options['domain']
        // /FEATURE: HAS_SUBGHZ
        changed |= this.lockOnFirst !== elrsState.options['lock-on-first-connection']
        changed |= this.enableModelMatch && this.modelId !== elrsState.config['modelid']
        changed |= !this.enableModelMatch && this.modelId !== 255
        changed |= this.forceTlmOff !== elrsState.config['force-tlm']
        changed |= JSON.stringify(this.osd) !== JSON.stringify(elrsState.options['surface-osd'])
        changed |= JSON.stringify(this.drive) !== JSON.stringify(elrsState.options['surface-drive'])
        return !!changed
    }
}
