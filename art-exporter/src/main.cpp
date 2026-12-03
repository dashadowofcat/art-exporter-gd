#include "Geode/cocos/base_nodes/CCNode.h"
#include "Geode/cocos/cocoa/CCGeometry.h"
#include "Geode/loader/Log.hpp"
#include "Geode/utils/file.hpp"
#include "alphalaneous.alphas-ui-pack/Image.hpp"
#include "alphalaneous.alphas-ui-pack/nodes/MirrorNode.hpp"
#include <Geode/Geode.hpp>
#include <Geode/Bindings.hpp>
#include <arc/future/Future.hpp>
#include <arc/time/Sleep.hpp>
#include <vector>
#include <alphalaneous.editortab_api/API.hpp>


using namespace geode::prelude;

#include <Geode/modify/EditorUI.hpp>
class $modify(MyEditorUI, EditorUI) {
	
	void onExportButtonPressed(CCObject*) {	
		std::vector<Ref<GameObject>> selected;
		for (auto obj : CCArrayExt<GameObject*>(this->getSelectedObjects())) {
			selected.push_back(obj);
		}

		this->deselectAll();

		this->runAction(CCSequence::create(
			CCDelayTime::create(0.05f),
			CallFuncExt::create([this, selected = std::move(selected)] {
				renderObjects(selected);
			}),
			nullptr
		));
	}

	void renderObjects(std::vector<Ref<GameObject>> const& selected){

		float padding = Mod::get()->getSettingValue<float>("padding");

		bool separateBlending = Mod::get()->getSettingValue<bool>("separate-blending");

		auto defaultPath = Mod::get()->getSettingValue<asp::fs::Path>("save-path");

		auto editor = LevelEditorLayer::get();

		CCNode* nodeToRender = editor->getChildByID("main-node")->getChildByID("batch-layer");

		// pre render

		auto originalScale = nodeToRender->getScale();
		nodeToRender->setScale(1);

		auto originalPosition = nodeToRender->getPosition();
		nodeToRender->setPosition(0, 0);

		
		for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)){
			
			bool same = false;
			
			for (auto selectedObj : CCArrayExt<GameObject*>(selected)){
				if(selectedObj == obj) same = true;
			}
			
			obj->setVisible(same);
		}
		
		for (auto obj : nodeToRender->getChildrenExt()){
			if(obj->getChildrenCount() == 0) obj->setVisible(false);
		}
		

		CCPoint bottomLeft = {std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
		CCPoint topRight = {std::numeric_limits<float>::min(), std::numeric_limits<float>::min()};

		for (const auto& gameObject : CCArrayExt<GameObject*>(selected)) {
			bottomLeft = findCorner(gameObject, bottomLeft, false);
			topRight = findCorner(gameObject, topRight, true);
		}

		for (auto selectedObj : CCArrayExt<GameObject*>(selected)){
			selectedObj->setPosition(selectedObj->getPosition() - bottomLeft + CCPoint{padding, padding});
		}

		auto contentSize = topRight - bottomLeft + (CCPoint{padding, padding} * 2);

		nodeToRender->DrawGridLayer::getChildByType()->setVisible(false);
		nodeToRender->setContentSize(contentSize);
		

		//rendering

		
		auto renderNode = alpha::ui::MirrorNode::create(nodeToRender);
		
		renderNode->setViewportSize(contentSize);
		
		if(separateBlending){
			for (auto selectedObj : CCArrayExt<GameObject*>(selected)){
				selectedObj->setVisible(!selectedObj->m_baseOrDetailBlending);
			}
		}

		renderNode->render();

		auto solidColorImage = renderNode->captureImage();

		if(separateBlending){
			for (auto selectedObj : CCArrayExt<GameObject*>(selected)){
				selectedObj->setVisible(selectedObj->m_baseOrDetailBlending);
			}
		}

		renderNode->render();

		auto blendingImage = renderNode->captureImage();

		for (auto selectedObj : CCArrayExt<GameObject*>(selected)){
			selectedObj->setVisible(true);
		}
		

		// post render

		for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)){
			obj->setVisible(true);
		}

		for (auto obj : nodeToRender->getChildrenExt()){
			if(obj->getChildrenCount() == 0) obj->setVisible(true);
		}

		for (auto selectedObj : CCArrayExt<GameObject*>(selected)){
			selectedObj->setPosition(selectedObj->getPosition() + bottomLeft - CCPoint{padding, padding});
		}

		nodeToRender->DrawGridLayer::getChildByType()->setVisible(true);
		nodeToRender->setContentSize({0, 0});

		nodeToRender->setScale(originalScale);

		nodeToRender->setPosition(originalPosition);


		// save images

		Ref<alpha::ui::Image> solidColorImageRef = solidColorImage;
		Ref<alpha::ui::Image> blendingImageRef = blendingImage;

		file::FilePickOptions options {
        	.defaultPath = defaultPath / "export.png",
			.filters = {{ "image File", { "*.png" } }}
		};

		async::spawn(
        	file::pick(file::PickMode::SaveFile, options),
			[solidColorImageRef, blendingImageRef, separateBlending](Result<std::optional<asp::fs::Path>> result) {
				if (!result) return;

				auto opt = std::move(result).unwrap();
				if (!opt) return;

				std::filesystem::path solidPath = opt->string();
				solidPath.replace_extension(".png");

				std::filesystem::path blendingPath = solidPath;
				blendingPath.replace_filename(solidPath.stem().string() + "_blending.png");

				if(separateBlending){
					if (solidColorImageRef->saveToFile(solidPath.string().c_str()) && blendingImageRef->saveToFile(blendingPath.string().c_str())) {
						FLAlertLayer::create("Info", "image saved successfully!!", "OK")->show();
					}
				}
				else{
					if (solidColorImageRef->saveToFile(solidPath.string().c_str())) {
						FLAlertLayer::create("Info", "image saved successfully!!", "OK")->show();
					}
				}
			}
		);

		// reselect

		auto array = CCArray::create();

		for (auto const& obj : selected) {
			array->addObject(obj);
		}

		selectObjects(array, false);
	}

	CCPoint findCorner(CCNode* node, CCPoint currentPoint, bool topRight){
		CCPoint cornerWS = topRight ? node->getPosition() + node->getContentSize() : node->getPosition();

		if (topRight) {
			currentPoint.x = std::max(currentPoint.x, cornerWS.x);
			currentPoint.y = std::max(currentPoint.y, cornerWS.y);
		}
		else {
			currentPoint.x = std::min(currentPoint.x, cornerWS.x);
			currentPoint.y = std::min(currentPoint.y, cornerWS.y);
		}
		
		return currentPoint;
	}

	bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto editMode = alpha::editor_tabs::getMode(alpha::editor_tabs::Edit);

        auto btn = alpha::editor_tabs::createEditButton(
            CCSprite::createWithSpriteFrameName("Screenshot 2023-10-27 195418.png"_spr),
            1,
            [this] (CCMenuItemSpriteExtra* sender) {
                onExportButtonPressed(sender);
            }
        );

        auto editTab = editMode->getTab("edit");
        editTab->getNode()->addItem(btn);

        return true;
    }
	
};