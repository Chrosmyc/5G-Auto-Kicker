import { CameraHelper, PerspectiveCamera } from "three"
import { CAMERA_DEFAULT_SETTINGS, CameraSettings } from "./camera.config"
import { supplement } from "../../global/utility/util"


export function setupCamera(aspectRatio: number, settings?: Partial<CameraSettings>): [PerspectiveCamera, CameraHelper] {
  const { fov, position, renderDistance } = supplement(settings, CAMERA_DEFAULT_SETTINGS.camera)
  const [near, far] = renderDistance

  const cam = new PerspectiveCamera(
    fov,
    aspectRatio,
    near,
    far
  )
  cam.position.set(...position)
  cam.lookAt(0, 0, 0)
  cam.rotateX(-Math.PI / 2)

  const camhelper = new CameraHelper(cam)
  return [cam, camhelper]
}