#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/CommentCell.hpp>
#include <hiimjasmine00.user_data_api/Events.hpp>
#define USER_DATA_API_EVENTS
#include <hiimjasmine00.user_data_api/UserDataAPI.hpp>

using namespace geode::prelude;

CCGLProgram* getShader() {
    auto cache = CCShaderCache::sharedShaderCache();
    auto key = "shader"_spr;

    if (auto existing = cache->programForKey(key)) {
        return existing;
    }

    const char* vertShader = R"(
        attribute vec4 a_position;
        attribute vec2 a_texCoord;
        attribute vec4 a_color;

        varying vec4 v_fragmentColor;
        varying vec2 v_texCoord;

        void main() {
            gl_Position = CC_MVPMatrix * a_position;
            v_fragmentColor = a_color;
            v_texCoord = a_texCoord;
        }
    )";

    const char* fragShader = R"(
        varying vec2 v_texCoord;
        varying vec4 v_fragmentColor;
        uniform sampler2D CC_Texture0;
        uniform vec4 u_cutoutRect;

        void main() {
            if (gl_FragCoord.x >= u_cutoutRect.x && gl_FragCoord.x <= u_cutoutRect.z &&
                gl_FragCoord.y >= u_cutoutRect.y && gl_FragCoord.y <= u_cutoutRect.w) {
                discard;
            }

            gl_FragColor = v_fragmentColor * texture2D(CC_Texture0, v_texCoord);
        }
    )";

    auto program = new CCGLProgram();
    program->initWithVertexShaderByteArray(vertShader, fragShader);
    program->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
    program->addAttribute(kCCAttributeNameColor, kCCVertexAttrib_Color);
    program->addAttribute(kCCAttributeNameTexCoord, kCCVertexAttrib_TexCoords);
    program->link();
    program->updateUniforms();

    cache->addProgram(program, key);
    program->release();

    return program;
}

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
		if (auto l = m_mainLayer->getChildByIDRecursive("floor-line")) {
        	l->setShaderProgram(CCShaderCache::sharedShaderCache()->programForKey(kCCShader_PositionTextureColor));
    	}
    }

	// to make the floor line not overlap with the pronouns. There must be a better way but idk
	void applyShader(CCNode* targetLine, CCNode* targetTextOrBtn) {
    	if (!targetLine || !targetTextOrBtn || !targetTextOrBtn->getParent()) return;

    	auto program = getShader();
    	if (!program) return;

    	auto rect = targetTextOrBtn->boundingBox();
    	float padLeft = 3.75f;
    	float padRight = 1.75f;

    	auto bottomLeft = targetTextOrBtn->getParent()->convertToWorldSpace({ rect.getMinX() - padLeft, rect.getMinY() });
    	auto topRight = targetTextOrBtn->getParent()->convertToWorldSpace({ rect.getMaxX() + padRight, rect.getMaxY() });

    	auto view = CCEGLView::sharedOpenGLView();
    	float scaleX = view->getScaleX();
    	float scaleY = view->getScaleY();

    	program->use();
    	int loc = glGetUniformLocation(program->getProgram(), "u_cutoutRect");
    	glUniform4f(loc, bottomLeft.x * scaleX, bottomLeft.y * scaleY, topRight.x * scaleX, topRight.y * scaleY);

    	targetLine->setShaderProgram(program);
	}

	 void loadPageFromUserInfo(GJUserScore* score) {
		ProfilePage::loadPageFromUserInfo(score);

        WeakRef<PR> weakSelf = this;

		user_data::handleProfilePage(this, [weakSelf](GJUserScore* score) {
			queueInMainThread([weakSelf, score = Ref<GJUserScore>(score)]() {
				auto self = weakSelf.lock(); // i LOVE geode v6 man (im gonna kms)
            	if (!self || !self->m_mainLayer) return;

            	self->clearPronouns();

				auto mod = Mod::get();
        		auto winSize = CCDirector::get()->getWinSize();
				auto layer = self->m_mainLayer;
				auto line = layer->getChildByIDRecursive("floor-line");
				auto leftLine = layer->getChildByIDRecursive("dasshu.badgified/separator-left");
				auto rightLine = layer->getChildByIDRecursive("dasshu.badgified/separator-right");
				auto badgeAPIContainer = layer->getChildByIDRecursive("dasshu.badgified/badges-container");
				auto progressMod = layer->getChildByIDRecursive("itzkiba.better_progression/tier-bar");
            	auto usernameMenu = layer->getChildByIDRecursive("username-menu");
				auto buttonText = CCLabelBMFont::create(mod->getSettingValue<std::string>("pronouns-text").c_str(), "bigFont.fnt");
				auto myID = GJAccountManager::get()->m_accountID;
				bool hasBadges = false;

				if (auto badgified = Loader::get()->getLoadedMod("dasshu.badgified")) {
    				if (badgified->getSettingValue<bool>("alternative-profile-badge-design")) {
        				hasBadges = badgeAPIContainer && badgeAPIContainer->getChildrenCount() > 0;
    				}
				}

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

        			button->setPosition({ 0.5f * winSize.width, 0.83f * winSize.height });
					button->setScale(0.475f);
					button->m_baseScale = 0.475f; // dont go to 1.0 you bitch

					if (hasBadges && progressMod) {
						button->setPosition({ 0.5f * winSize.width, 0.5225f * winSize.height });
						button->setPosition({ button->getPositionX(), button->getPositionY() -3.0f }); // ugly but idc
						button->setScale(0.45f);
						button->m_baseScale = 0.45f; // dont go to 1.0 you bitch
					} else if (hasBadges) {
						button->setPosition({ 0.5f * winSize.width, 0.5225f * winSize.height });
					} else if (!hasBadges && leftLine && rightLine) {
						line->setVisible(true);
						leftLine->setVisible(false);
						rightLine->setVisible(false);
					}

					button->setID("pr-button"_spr);

					menu->addChild(button);
					menu->updateLayout();

					layer->addChild(menu);

					self->applyShader(line, button);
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

        			buttonText->setPosition({ 0.5f * winSize.width, 0.83f * winSize.height });
					buttonText->setScale(0.475f);

					if (hasBadges && progressMod) {
						buttonText->setPosition({ 0.5f * winSize.width, 0.5225f * winSize.height });
						buttonText->setPosition({ buttonText->getPositionX(), buttonText->getPositionY() -3.0f }); // ugly but idc
						buttonText->setScale(0.45f);
					} else if (hasBadges) {
						buttonText->setPosition({ 0.5f * winSize.width, 0.5225f * winSize.height });
					} else if (!hasBadges && leftLine && rightLine) {
						line->setVisible(true);
						leftLine->setVisible(false);
						rightLine->setVisible(false);
					}

					buttonText->setID("pr-label"_spr);

					layer->addChild(buttonText);

					self->applyShader(line, buttonText);
				}

				buttonText->setID("pr-button-text"_spr);
			});
		});
	}

	void onPrSettings(CCObject*) {
        openSettingsPopup(Mod::get(), false);
    }
};

$on_mod(Loaded) {
	queueInMainThread([]() {
        getShader();
    });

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
