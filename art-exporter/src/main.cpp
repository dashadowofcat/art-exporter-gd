#include "Geode/cocos/base_nodes/CCNode.h"
#include "Geode/loader/Log.hpp"
#include "alphalaneous.alphas-ui-pack/nodes/MirrorNode.hpp"
#include <Geode/Geode.hpp>
#include <Geode/binding/DrawGridLayer.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>


using namespace geode::prelude;

#include <Geode/modify/EditorUI.hpp>
class $modify(MyEditorUI, EditorUI) {

	void onExportButtonPressed(CCObject*) {

		// int width = Mod::get()->getSettingValue<int>("image-width");
		// int height = Mod::get()->getSettingValue<int>("image-height");
		auto savePath = Mod::get()->getSettingValue<asp::fs::Path>("save-path") / "exported.png";

		auto objects = this->getSelectedObjects();
		this->deselectAll();

		CCNode* nodeToRender = LevelEditorLayer::get()->getChildByID("main-node")->getChildByID("batch-layer");

		
		nodeToRender->DrawGridLayer::getChildByType()->setVisible(false);
		nodeToRender->setContentSize({200, 200});


		// for (auto obj : nodeToRender->getChildrenExt()){
		// 	for (auto selected : CCArrayExt<GameObject*>(objects)){
		// 		if(selected->getParent() != obj) obj->setVisible(false);
		// 	}
		// }


		auto renderNode = alpha::ui::MirrorNode::create(nodeToRender);

		auto img = renderNode->captureImage();

		if (img->saveToFile(savePath.string().c_str())) {
			FLAlertLayer::create("Info", "it works!!", "OK")->show();
		}

		// for (auto obj : nodeToRender->getChildrenExt()){
		// 	obj->setVisible(true);
		// }

		nodeToRender->DrawGridLayer::getChildByType()->setVisible(true);
		nodeToRender->setContentSize({0, 0});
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