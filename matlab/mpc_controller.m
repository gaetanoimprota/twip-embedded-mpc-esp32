%%
Ts = 0.01;          % 100 Hz

G_d = c2d(G0, Ts);

plant = setmpcsignals(G_d, 'MV', 1); %MV: tensione ai motori

P  = 60; % alto per avere stabilità!
M  = 6;

mpcobj = mpc(plant, Ts, P, M);

%% Scale-factor

mpcobj.MV(1).ScaleFactor = 24; % u tra [-12, 12] V

% y = x = [x; x_dot; theta; theta_dot]:
mpcobj.OV(1).ScaleFactor = 1.0;
mpcobj.OV(2).ScaleFactor = 1.2;
mpcobj.OV(3).ScaleFactor = 0.4;
mpcobj.OV(4).ScaleFactor = 4.0;

%%
% Hard constraint sulla tensione ai motori
mpcobj.MV.Min = -12;
mpcobj.MV.Max =  12;

% Soft constraint sull'angolo di pitch
mpcobj.OV(3).Min    = -0.28; % circa 16 gradi
mpcobj.OV(3).Max    =  0.28;
mpcobj.OV(3).MinECR =  1;
mpcobj.OV(3).MaxECR =  1;

mpcobj.Weights.OV     = [0.60,  1.50,   1.70,   0.85];
mpcobj.Weights.MV     = 0.90;
mpcobj.Weights.MVRate = 0.30;

% No osservatore: lo stato viene tutto misurato dai sensori
setoutdist(mpcobj, 'model', ss(zeros(4, 1)));
setEstimator(mpcobj, 'custom');

%%
%review(mpcobj);

%% Code generation per HW
mpcobj.Optimizer.UseSuboptimalSolution = true;
mpcobj.Optimizer.MaxIter = 40;

[configData, stateData, onlineData] = getCodeGenerationData(mpcobj, DataType="single");

% configurazione Coder per esp32
cfg = coder.config('lib');
cfg.TargetLang = 'C';
cfg.GenCodeOnly = true;
cfg.EnableDynamicMemoryAllocation = false;
cfg.HardwareImplementation.ProdHWDeviceType = 'Generic->32-bit Embedded Processor';

x_type   = coder.typeof(stateData.Plant);
ref_type = coder.typeof(onlineData.signals.ref);
args = {x_type, ref_type, coder.Constant(configData), coder.Constant(stateData), coder.Constant(onlineData)};

codegen -config cfg twip_mpc_step -args args -report