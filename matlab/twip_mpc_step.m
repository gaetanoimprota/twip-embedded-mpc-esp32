function u = twip_mpc_step(x_meas, ref, configData, initState, initOnline) %#codegen
persistent stateData
if isempty(stateData)
    stateData = initState;
end

stateData.Plant = x_meas;

onlineData = initOnline;
onlineData.signals.ref = ref;

[u, stateData] = mpcmoveCodeGeneration(configData, stateData, onlineData);
end