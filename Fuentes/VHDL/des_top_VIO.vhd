library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;

entity des_top_VIO is
    port (
        clk : in std_logic
    );
end entity;

architecture des_top_VIO_arq of des_top_VIO is

    signal probe_rst : std_logic;
    signal probe_enable : std_logic;
    signal probe_enc_dec_mode : std_logic;
    signal probe_data_i : std_logic_vector(63 downto 0);
    signal probe_key_i : std_logic_vector(63 downto 0);
    signal probe_data_o : std_logic_vector(63 downto 0);

    component vio
        port (
            clk : in std_logic;
            probe_in0 : in std_logic_vector(63 downto 0);
            probe_out0 : out std_logic_vector(0 downto 0);
            probe_out1 : out std_logic_vector(0 downto 0);
            probe_out2 : out std_logic_vector(0 downto 0);
            probe_out3 : out std_logic_vector(63 downto 0);
            probe_out4 : out std_logic_vector(63 downto 0)
        );
    end component;

begin

    des_top_inst : entity work.des_top
        port map(
            clk => clk,
            rst => probe_rst,
            enable => probe_enable,
            enc_dec_mode => probe_enc_dec_mode,
            data_i => probe_data_i,
            key_i => probe_key_i,
            data_o => probe_data_o
        );

    vio_inst : vio
    port map(
        clk => clk,
        probe_in0 => probe_data_o,
        probe_out0(0) => probe_rst,
        probe_out1(0) => probe_enable,
        probe_out2(0) => probe_enc_dec_mode,
        probe_out3 => probe_data_i,
        probe_out4 => probe_key_i
    );

end architecture;