import {
  Box3,
  EventListener,
  Object3D,
  Object3DEventMap,
  PerspectiveCamera,
  Scene,
  Vector3,
  WebGLRenderer,
} from "three";
import { degToRad } from "three/src/math/MathUtils.js";
import { OrbitControls, OrbitControlsEventMap } from "three/examples/jsm/Addons.js";
import { buildScene } from "./scene/scene.util";
import { setupRenderer } from "./util/renderer.util";
import { setupLighting } from "./light/light.util";
import { setupCamera } from "./camera/camera.util";
import { setupControls } from "./camera/control.util";
import { setupFloor } from "./scene/floor.util";
import { VrConfig } from "../global/types/config.types";


const USE_HELPERS = false;

export class VRManager {

  /*
   *  Attributes 
   */

  private _scene: Scene
  private _camera: PerspectiveCamera
  private _controls: OrbitControls
  private _renderer: WebGLRenderer

  constructor(settings?: Partial<VrConfig>) {
    this._scene = buildScene(settings?.scene)
    this._renderer = setupRenderer()

    const [dirLight, ambientLight, dirLightHelper] = setupLighting(settings?.light)
    const [cam, camHelper] = setupCamera(window.innerWidth / window.innerHeight, settings?.camera)
    const floors = setupFloor(settings?.floor)

    this._camera = cam
    this._controls = setupControls(cam, this._renderer.domElement, settings?.controls)


    this._setupResizeObserver()


    this._scene.add(cam, dirLight, ambientLight, ...floors)

    if (USE_HELPERS) {
      this._scene.add(camHelper, dirLightHelper)
    }
  }

  /*
   * PUBLIC
   */

  //getters & setters
  get domElement() { return this._renderer.domElement }
  get renderer() { return this._renderer }

  get cameraPosition() { return this._camera.position.toArray() }
  set cameraPosition(pos: [number, number, number]) {
    this._camera.position.set(...pos)
  }



  //funcs
  addControlEventListener<T extends keyof OrbitControlsEventMap>
    (type: T,
      listener: EventListener<OrbitControlsEventMap[T], T, OrbitControls>)
    : void {
    this._controls.addEventListener(type, listener)
  }

  resetControls() {
    this._controls.reset()
  }

  animate() {
    requestAnimationFrame(this.animate.bind(this))
    this._controls.update()
    this._renderer.render(this._scene, this._camera)
  }

  insertToScene(...object: Object3D<Object3DEventMap>[]) {
    this._scene.add(...object)
  }

  center(object: Object3D<Object3DEventMap>) {
    if (this._scene.getObjectById(object.id) === undefined) throw new Error('Object not in Scene; cannot center it')

    const boundingBox = new Box3().setFromObject(object)

    const objectCenter = new Vector3()
    boundingBox.getCenter(objectCenter) //copies center into robotCenter variable

    this._camera.lookAt(objectCenter)
    object.position.x = -objectCenter.x
    object.position.z = - objectCenter.z
  }

  rotate(object: Object3D<Object3DEventMap>, axis: 'x' | 'y' | 'z', degree: number) {
    object.rotation[axis] += degToRad(degree)
  }

  addShadowTo(object: Object3D<Object3DEventMap>) {
    object.traverse(c => {
      c.castShadow = true;
      c.receiveShadow = true
    })
    object.updateMatrixWorld(true);
  }


  /*
   * HTML Helper Observers
   */

  /**
  * Sets up an Mutation Observer that checks wether or not the viewer has been added into the DOM.\
  * If yes it sets an event listener for it
  */
  private _setupResizeObserver() {

    const config = { childList: true, subtree: true };

    const mutationObserver = new MutationObserver(() => {
      if (!document.body.contains(this._renderer.domElement)) return

      const resizeCb = () => this._onResize(this._renderer.domElement.parentElement)

      window.addEventListener('resize', resizeCb)
      mutationObserver.disconnect()

      resizeCb()
    })

    mutationObserver.observe(document.body, config)
  }

  private _onResize(parent: HTMLElement | null) {
    if (parent === null) return

    const dims = parent.getBoundingClientRect()
    this._renderer.setSize(dims.width, dims.height)
    this._camera.aspect = dims.width / dims.height
    this._camera.updateProjectionMatrix()
  }

}
