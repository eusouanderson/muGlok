interface IResolutionOptionData {
  index: number;
  width: number;
  height: number;
  label: string;
  aspect: string;
  fitsWindowed: boolean;
  fitsFullscreen: boolean;
}

interface IClientConfigResponse {
  resolution: number;
  screenMode: number;
  colorDeph: number;
  sound: number;
  music: number;
  language: string;
  availableResolution: IResolutionOptionData[];
  availableLanguages: [string, string][];
}
