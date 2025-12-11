/**
 * NALU
 * [start_code] [3,4]byte
 * - 0x000001
 * - 0x00000001
 * 
 * [NALU_header] 1byte
 * F NRI NRI Type Type Type Type Type
 * F:forbidden_zero_bit
 * NRI:nal_ref_idc
 * Type:
 * 1~5:VCL
 * 6:SEI
 * 7:SPS
 * 8:PPS
 * 9:Access Unit Delimiter(AUD)
 * 
 * [RBSP] 真实负载长度(可变)
 * SEI payload: 你存的 double 时间戳
 * ...
 * Slice data: 视频帧压缩数据
 * 
 * [rbsp_trailing_bits] 1byte
 * 固定值0x80
 * 只存在：byte-stream 中，SEI、SPS、PPS NALU 尾部
 */