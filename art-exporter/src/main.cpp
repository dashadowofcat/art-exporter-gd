#include "Geode/cocos/base_nodes/CCNode.h"
#include "Geode/cocos/cocoa/CCGeometry.h"
#include "Geode/loader/Log.hpp"
#include <Geode/Geode.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>

using namespace geode::prelude;

#include <Geode/modify/EditorUI.hpp>
class $modify(MyEditorUI, EditorUI) {

	void onExportButtonPressed(CCObject*) {

		int width = Mod::get()->getSettingValue<int>("image-width");
		int height = Mod::get()->getSettingValue<int>("image-height");
		auto savePath = Mod::get()->getSettingValue<asp::fs::Path>("save-path") / "exported.png";

		auto rt = CCRenderTexture::create(width, height, CCTexture2DPixelFormat::kCCTexture2DPixelFormat_AI88);

		rt->beginWithClear(0, 0, 0, 0);
		
		auto objects = this->getSelectedObjects();
		
		log::info("-------------");

		CCPoint bottomLeft = {std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
		CCPoint topRight = {std::numeric_limits<float>::min(), std::numeric_limits<float>::min()};
		
		CCNode* batchNode = LevelEditorLayer::get()->getChildByID("main-node")->getChildByID("batch-layer");

		CCPoint originalPos = batchNode->getPosition();
		float originalSize = batchNode->getScale();

		batchNode->setPosition({0, 0});
		batchNode->setScale(1);
		
		for (const auto& gameObject : CCArrayExt<GameObject*>(objects)) {
			bottomLeft = visitAndGetNodeSize(gameObject, bottomLeft, false);
			topRight = visitAndGetNodeSize(gameObject, topRight, true);
		}

		log::info("bl {}", bottomLeft);

		for (const auto& gameObject : CCArrayExt<GameObject*>(objects)) {
			gameObject->setPosition(gameObject->getPosition() - bottomLeft);
			log::info("{}", gameObject->getPosition());
		}

		log::info("{}", rt->getSprite()->getTexture()->getContentSize());

		for (const auto& gameObject : CCArrayExt<GameObject*>(objects)) {
			gameObject->visit();
			log::info("visited");
		}

		// for (const auto& gameObject : CCArrayExt<GameObject*>(objects)) {
		// 	gameObject->setPosition(gameObject->getPosition() + bottomLeft);
		// }
		
		// batchNode->setPosition(batchOriginal);
		// batchNode->setScale(originalSize);

		rt->end();

		auto img = rt->newCCImage();

		if (img->saveToFile(savePath.string().c_str())) {
			FLAlertLayer::create("Info", "it works!!", "OK")->show();
		}

		img->release();
	}

	CCPoint visitAndGetNodeSize(CCNode* node, CCPoint currentPoint, bool topRight){
		CCPoint cornerWS = topRight ? node->getPosition() + node->getContentSize() : node->getPosition();

		if (topRight) {
			currentPoint.x = std::max(currentPoint.x, cornerWS.x);
			currentPoint.y = std::max(currentPoint.y, cornerWS.y);
		}
		else {
			currentPoint.x = std::min(currentPoint.x, cornerWS.x);
			currentPoint.y = std::min(currentPoint.y, cornerWS.y);
		}

		for (const auto& child : node->getChildrenExt()){
			currentPoint = visitAndGetNodeSize(child, currentPoint, topRight);
		}
		
		return currentPoint;
	}

	void createMoveMenu() {
		EditorUI::createMoveMenu();

		auto* btn = this->getSpriteButton("Screenshot 2023-10-27 195418.png"_spr, menu_selector(MyEditorUI::onExportButtonPressed), nullptr, 0.9f);
		m_editButtonBar->m_buttonArray->addObject(btn);
		auto rows = GameManager::sharedState()->getIntGameVariable("0049");
		auto cols = GameManager::sharedState()->getIntGameVariable("0050");
		m_editButtonBar->reloadItems(rows, cols);
	}
};