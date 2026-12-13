#include "EditableBMLabelProxy.hpp"

EditableBMLabelProxy* EditableBMLabelProxy::create() {
    auto ret = new EditableBMLabelProxy();
    if (ret && ret->init()) {
        ret->scheduleUpdate();
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

EditableBMLabelProxy* EditableBMLabelProxy::replace(
    CCLabelBMFont* existing,
    CCNode* inputParent,
    float width, std::string const& placeholder,
    std::function<void(std::string const&)> onSetValue,
    std::function<void(std::string const&)> onUpdate
) {
    if (!existing || !existing->getParent()) return nullptr;

    auto proxy = EditableBMLabelProxy::create();

    proxy->m_onSetValue = onSetValue;
    proxy->m_onUpdate = onUpdate;
    proxy->m_inputParent = inputParent;
    proxy->m_input = TextInput::create(width, placeholder.c_str());
    proxy->m_input->ignoreAnchorPointForPosition(false);
    proxy->m_input->setCallback([weak = WeakRef<EditableBMLabelProxy>(proxy)](std::string const& text) {
        if (auto self = weak.lock()) {
            self->onInputChanged(text);
        }
    });
    proxy->m_inputParent->addChild(proxy->m_input);

    auto parent = existing->getParent();
    parent->insertBefore(proxy, existing);

    proxy->setString(existing->getString());
    proxy->setScale(existing->getScale());
    proxy->setZOrder(existing->getZOrder());
    proxy->setOrderOfArrival(existing->getOrderOfArrival());
    proxy->setPosition(existing->getPosition());
    proxy->setAnchorPoint(existing->getAnchorPoint());
    proxy->setID(existing->getID());
    proxy->setTag(existing->getTag());
    proxy->setVisible(existing->isVisible());

    existing->removeFromParent();
    
    return proxy;
}

static float getWorldScale(CCNode* node) {
    if (auto parent = node->getParent()) {
        return getWorldScale(parent) * node->getScale();
    }
    return node->getScale();
}

void EditableBMLabelProxy::syncInput() {
    auto parent = this->getParent();
    if (!m_input || !m_inputParent || !parent) return;
    m_input->setPosition(
        m_inputParent->convertToNodeSpace(parent->convertToWorldSpace(m_obPosition))
    );
}

void EditableBMLabelProxy::update(float) {
    if (m_input && this->getParent()) {
        this->syncInput();
        m_input->setScale(getWorldScale(this) * .85f);
    }
}

void EditableBMLabelProxy::onEnter() {
    CCLabelBMFont::onEnter();
    // Removal with cleanup unschedules the update
    this->scheduleUpdate();
    if (m_input) m_input->setVisible(this->isVisible());
}

void EditableBMLabelProxy::onExit() {
    // The input is a child of the editor UI, not of the label, so it would
    // otherwise stay on screen on its own
    if (m_input) m_input->setVisible(false);
    CCLabelBMFont::onExit();
}

void EditableBMLabelProxy::setPosition(CCPoint const& pos) {
    CCLabelBMFont::setPosition(pos);
    this->syncInput();
}

void EditableBMLabelProxy::setScale(float scale) {
    CCLabelBMFont::setScale(scale);
    if (m_input) m_input->setScale(scale * .85f);
}

void EditableBMLabelProxy::setColor(ccColor3B const& color) {
    CCLabelBMFont::setColor(color);
    if (m_input) m_input->setTextColor(ccColor4B { color.r, color.g, color.b, 255 });
}

void EditableBMLabelProxy::updateLabel() {
    if (m_input) {
        this->setContentSize(m_input->getScaledContentSize());
    }
}

void EditableBMLabelProxy::setString(const char* str) {
    this->setString(str, true);
}

void EditableBMLabelProxy::setString(const char* str, bool needUpdateLabel) {
    CCLabelBMFont::setString(str, needUpdateLabel);
    if (m_input && !m_ignoreLabelUpdate) {
        m_ignoreLabelUpdate = true;
        m_input->setString(str);
        if (m_onUpdate) {
            m_onUpdate(str);
        }
        m_ignoreLabelUpdate = false;
    }
}

void EditableBMLabelProxy::onInputChanged(std::string const& text) {
    if (m_onSetValue && !m_ignoreLabelUpdate) {
        m_ignoreLabelUpdate = true;
        m_onSetValue(text);
        m_ignoreLabelUpdate = false;
    }
}

TextInput* EditableBMLabelProxy::getInput() const {
    return m_input;
}
