#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/CommentCell.hpp>
#include <hiimjasmine00.user_data_api/Events.hpp>
#define USER_DATA_API_EVENTS
#include <hiimjasmine00.user_data_api/UserDataAPI.hpp>

using namespace geode::prelude;

class $modify(PRComment, CommentCell) {
	void clearPronouns() {
        if (!m_mainLayer) return;
        if (auto t = m_mainLayer->getChildByIDRecursive("pr-comment-label"_spr)) t->removeFromParentAndCleanup(true);
        if (auto m = m_mainLayer->getChildByIDRecursive("pr-menu"_spr)) m->removeFromParentAndCleanup(true);
    }

    void loadFromComment(GJComment* comment) {
        CommentCell::loadFromComment(comment);

        if (!Mod::get()->getSettingValue<bool>("show-in-comments")) return;

        WeakRef<PRComment> weakSelf = this;
        user_data::handleCommentCell(this, [weakSelf](GJComment* comment) {
			queueInMainThread([weakSelf, comment = Ref<GJComment>(comment)]() {
            	auto self = weakSelf.lock(); // i LOVE geode v6 man (im gonna kms)
            	if (!self || !self->m_mainLayer) return;

				self->clearPronouns();

            	auto mod = Mod::get();
        		auto winSize = CCDirector::get()->getWinSize();
				auto layer = self->m_mainLayer;
				auto buttonText = CCLabelBMFont::create(mod->getSettingValue<std::string>("pronouns-text").c_str(), "bigFont.fnt");
				auto myID = GJAccountManager::get()->m_accountID;
	
				auto usernameBtn = layer->getChildByIDRecursive("username-button");
				if (!usernameBtn || !usernameBtn->getParent()) return;

				auto rightEdge = [&](CCNode* n) {
                	auto bb = n->boundingBox();
                	auto world = n->getParent()->convertToWorldSpace({ bb.getMaxX(), bb.getMidY() });
                	return layer->convertToNodeSpace(world);
            	};

            	auto pos = rightEdge(usernameBtn);

            	if (self->m_comment && self->m_comment->m_percentage > 0) {
                	if (auto pct = layer->getChildByIDRecursive("percentage-label")) {
                    	if (pct->getParent()) {
                        	auto p = rightEdge(pct);
                        	if (p.x > pos.x) pos = p;
                    	}
                	}
            	}

            	if (comment->m_accountID == myID) {
					auto button = CCMenuItemSpriteExtra::create(buttonText, layer, menu_selector(PRComment::onPrSettings));
					auto menu = CCMenu::create();

					buttonText->setColor(mod->getSettingValue<ccColor3B>("text-color"));
					buttonText->setString(mod->getSettingValue<std::string>("pronouns-text").c_str());

					menu->setPosition({ 0.0f, 0.0f });
					menu->setID("pr-menu"_spr);

        			button->setScale(0.25f);
        			button->setAnchorPoint({ 0.f, 0.5f });
        			button->setPosition({ pos.x + 4.f, pos.y });
					button->m_baseScale = 0.25f; // dont go to 1.0 you bitch

					button->setID("pr-button"_spr);

					menu->addChild(button);
					menu->updateLayout();

					layer->addChild(menu);
				} else {
					auto result = user_data::get<matjson::Value>(comment);
					if (result.isErr()) return;

    				if (result.isOk()) {
        				auto val = result.unwrap();
        				auto text = val["text"].asString().unwrapOr("");
        				auto colorStr = val["color"].asString().unwrapOr("");
        				if (!text.empty()) {
            				int r, g, b;
            				sscanf(colorStr.c_str(), "%d,%d,%d", &r, &g, &b);
            				buttonText->setString(text.c_str());
            				buttonText->setColor({ (GLubyte)r, (GLubyte)g, (GLubyte)b });
        				} else {
							return;
						}
					}
				
        			buttonText->setScale(0.25f);
        			buttonText->setAnchorPoint({ 0.f, 0.5f });
        			buttonText->setPosition({ pos.x + 4.f, pos.y });

					layer->addChild(buttonText);
				}

				buttonText->setID("pr-comment-label"_spr);
			});
		});
	}

	void onPrSettings(CCObject*) {
        openSettingsPopup(Mod::get(), false);
    }
};

class $modify(PR, ProfilePage) {
	void clearPronouns() {
        if (!m_mainLayer) return;
        if (auto t = m_mainLayer->getChildByIDRecursive("pr-button-text"_spr)) t->removeFromParentAndCleanup(true);
        if (auto m = m_mainLayer->getChildByIDRecursive("pr-menu"_spr)) m->removeFromParentAndCleanup(true);
    }

	 void loadPageFromUserInfo(GJUserScore* score) {
		ProfilePage::loadPageFromUserInfo(score);

        WeakRef<PR> weakSelf = this;

		user_data::handleProfilePage(this, [weakSelf](GJUserScore* score) {
			auto self = weakSelf.lock(); // i LOVE geode v6 man (im gonna kms)
            if (!self || !self->m_mainLayer) return;

            self->clearPronouns();

			auto mod = Mod::get();
        	auto winSize = CCDirector::get()->getWinSize();
			auto layer = self->m_mainLayer;
            auto usernameMenu = layer->getChildByIDRecursive("username-menu");
			auto buttonText = CCLabelBMFont::create(mod->getSettingValue<std::string>("pronouns-text").c_str(), "bigFont.fnt");
			auto myID = GJAccountManager::get()->m_accountID;

			if (score->m_accountID == myID) {
				auto button = CCMenuItemSpriteExtra::create(buttonText, layer, menu_selector(PR::onPrSettings));
				auto menu = CCMenu::create();

				buttonText->setColor(mod->getSettingValue<ccColor3B>("text-color"));
				buttonText->setString(mod->getSettingValue<std::string>("pronouns-text").c_str());

				menu->setPosition({ 0.0f, 0.0f });
				menu->setID("pr-menu"_spr);
				
				if (usernameMenu) {
					menu->setZOrder(usernameMenu->getZOrder() + 1);
				}

        		button->setPosition({ 0.5f * winSize.width, 0.5225f * winSize.height });
				button->setScale(0.4);
				button->m_baseScale = 0.4; // dont go to 1.0 you bitch

				button->setID("pr-button"_spr);

				menu->addChild(button);
				menu->updateLayout();

				layer->addChild(menu);
			} else {
				auto result = user_data::get<matjson::Value>(score);
				if (result.isErr()) return;

    			if (result.isOk()) {
        			auto val = result.unwrap();
        			auto text = val["text"].asString().unwrapOr("");
        			auto colorStr = val["color"].asString().unwrapOr("");
        			if (!text.empty()) {
            			int r, g, b;
            			sscanf(colorStr.c_str(), "%d,%d,%d", &r, &g, &b);
            			buttonText->setString(text.c_str());
            			buttonText->setColor({ (GLubyte)r, (GLubyte)g, (GLubyte)b });
        			} else {
						return;
					}
				}
				
        		buttonText->setPosition({ 0.5f * winSize.width, 0.5225f * winSize.height });
				buttonText->setScale(0.4);

				layer->addChild(buttonText);
			}

			buttonText->setID("pr-button-text"_spr);
		});
	}

	void onPrSettings(CCObject*) {
        openSettingsPopup(Mod::get(), false);
    }
};

$on_mod(Loaded) {
	auto pronouns = Mod::get()->getSettingValue<std::string>("pronouns-text");
	auto c = Mod::get()->getSettingValue<cocos2d::ccColor3B>("text-color");
	matjson::Value data = matjson::makeObject({
    	{"text", pronouns},
    	{"color", fmt::format("{},{},{}", c.r, c.g, c.b)}
	});
	user_data::upload(data);
	
	listenForAllSettingChanges([](std::string_view key, std::shared_ptr<SettingV3> setting) {
		auto pronouns = Mod::get()->getSettingValue<std::string>("pronouns-text");
		auto c = Mod::get()->getSettingValue<cocos2d::ccColor3B>("text-color");
		matjson::Value data = matjson::makeObject({
    		{"text", pronouns},
    		{"color", fmt::format("{},{},{}", c.r, c.g, c.b)}
		});
		user_data::upload(data);
	});
}
